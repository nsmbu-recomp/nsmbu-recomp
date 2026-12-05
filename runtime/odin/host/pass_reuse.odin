package host

import "core:c"

@(private = "file")
pass_cstring_len :: proc(s: cstring) -> int {
	if s == nil {
		return 0
	}
	b := ([^]u8)(s)
	n := 0
	for b[n] != 0 {
		n += 1
	}
	return n
}

@(private = "file")
pass_name_has :: proc(name: cstring, want: string) -> bool {
	if name == nil {
		return false
	}
	name_b := ([^]u8)(name)
	name_len := pass_cstring_len(name)
	want_len := len(want)
	if name_len < want_len {
		return false
	}
	last_start := name_len - want_len
	for start in 0 ..= last_start {
		match := true
		for j in 0 ..< want_len {
			if name_b[start + j] != want[j] {
				match = false
				break
			}
		}
		if match {
			return true
		}
	}
	return false
}

@(export)
gfx_gpu_default :: proc(vendor: u32, name: cstring, on: ^c.bool, reason: ^c.int) {
	if on == nil || reason == nil {
		return
	}
	on_val: bool
	reason_val: int
	switch {
	case vendor == 0x13B5:
		on_val = true
		reason_val = 0
	case vendor == 0x1010:
		on_val = true
		reason_val = 1
	case pass_name_has(name, "Mali"):
		on_val = true
		reason_val = 2
	case pass_name_has(name, "PowerVR"):
		on_val = true
		reason_val = 3
	case vendor == 0x5143:
		on_val = false
		reason_val = 4
	case vendor == 0x106B:
		on_val = false
		reason_val = 5
	case:
		on_val = false
		reason_val = 6
	}
	on^ = on_val ? c.bool(true) : c.bool(false)
	reason^ = c.int(reason_val)
}

@(export)
gfx_subset_candidates :: proc(
	pass_colors: [^]rawptr,
	pass_slices, pass_addr: [^]u32,
	pass_depth: rawptr,
	pass_depth_slice, pass_w, pass_h: u32,
	draw_colors: [^]rawptr,
	draw_slices: [^]u32,
	draw_depth: rawptr,
	draw_depth_slice, draw_w, draw_h: u32,
	absent: ^u32,
) {
	if pass_colors == nil ||
	   pass_slices == nil ||
	   pass_addr == nil ||
	   draw_colors == nil ||
	   draw_slices == nil ||
	   absent == nil {
		return
	}

	if draw_colors[0] == nil ||
	   draw_colors[0] != pass_colors[0] ||
	   draw_slices[0] != pass_slices[0] {
		absent^ = 0
		return
	}
	if draw_depth != pass_depth || (draw_depth != nil && draw_depth_slice != pass_depth_slice) {
		absent^ = 0
		return
	}
	if draw_w != pass_w || draw_h != pass_h {
		absent^ = 0
		return
	}

	absent_val: u32 = 0
	for i in 1 ..= 7 {
		if draw_colors[i] != nil {
			if draw_colors[i] != pass_colors[i] || draw_slices[i] != pass_slices[i] {
				absent^ = 0
				return
			}
		} else if pass_colors[i] != nil {
			if pass_addr[i] == 0 {
				absent^ = 0
				return
			}
			absent_val |= u32(1) << u32(i)
		}
	}
	absent^ = absent_val
}

@(private = "file")
gfx_samples_target :: proc(sampled, addr, bytes: u32) -> bool {
	if sampled == 0 || addr == 0 {
		return false
	}
	lo := addr & ~u32(0x7FF)
	hi := u64(addr) + u64(bytes != 0 ? bytes : 1)
	return u64(sampled) >= u64(lo) && u64(sampled) < hi
}

@(private = "file")
gfx_samples_absent :: proc(
	pass_addr, pass_bytes, pass_mip_addr: [^]u32,
	absent: u32,
	sampled: [^]u32,
	sampled_count: int,
) -> bool {
	for i in 1 ..= 7 {
		if ((absent >> u32(i)) & 1) == 0 {
			continue
		}
		for t in 0 ..< sampled_count {
			s := sampled[t]
			if gfx_samples_target(s, pass_addr[i], pass_bytes[i]) ||
			   gfx_samples_target(s, pass_mip_addr[i], pass_bytes[i]) {
				return true
			}
		}
	}
	return false
}

@(export)
gfx_subset_absent :: proc(
	pass_colors: [^]rawptr,
	pass_slices, pass_addr, pass_bytes, pass_mip_addr: [^]u32,
	pass_depth: rawptr,
	pass_depth_slice, pass_w, pass_h: u32,
	draw_colors: [^]rawptr,
	draw_slices: [^]u32,
	draw_depth: rawptr,
	draw_depth_slice, draw_w, draw_h: u32,
	sampled: [^]u32,
	sampled_count: c.size_t,
	absent: ^u32,
) {
	if pass_colors == nil ||
	   pass_slices == nil ||
	   pass_addr == nil ||
	   pass_bytes == nil ||
	   pass_mip_addr == nil ||
	   draw_colors == nil ||
	   draw_slices == nil ||
	   absent == nil {
		return
	}

	candidates: u32 = 0
	gfx_subset_candidates(
		pass_colors,
		pass_slices,
		pass_addr,
		pass_depth,
		pass_depth_slice,
		pass_w,
		pass_h,
		draw_colors,
		draw_slices,
		draw_depth,
		draw_depth_slice,
		draw_w,
		draw_h,
		&candidates,
	)

	count: int = int(sampled_count)
	if sampled == nil {
		count = 0
	}

	if candidates == 0 ||
	   gfx_samples_absent(pass_addr, pass_bytes, pass_mip_addr, candidates, sampled, count) {
		absent^ = 0
		return
	}
	absent^ = candidates
}

@(export)
gfx_target_bytes :: proc(
	data_size, pitch, height, slices, bytes_per_block: u32,
	out: ^u32,
) {
	if out == nil {
		return
	}
	slice_count := slices
	if slice_count == 0 {
		slice_count = 1
	}
	geometry := u64(pitch) * u64(height) * u64(slice_count) * u64(bytes_per_block)
	bytes := geometry
	if u64(data_size) > geometry {
		bytes = u64(data_size)
	}
	if bytes > 0xFFFF_FFFF {
		out^ = 0xFFFF_FFFF
	} else {
		out^ = u32(bytes)
	}
}

@(export)
gfx_clear_mask :: proc(absent: u32, out: ^u32) {
	if out == nil {
		return
	}
	m: u32 = 0
	for i in 0 ..< 8 {
		if ((absent >> u32(i)) & 1) != 0 {
			m |= u32(0xF) << u32(4 * i)
		}
	}
	out^ = m
}