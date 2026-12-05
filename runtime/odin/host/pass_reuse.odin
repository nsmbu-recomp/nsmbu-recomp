package host

import "core:c"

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