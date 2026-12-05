package host

import "core:c"

@(export)
joints_stale :: proc(hidden: c.bool, rec, before: [^]u32) -> c.bool {
	if !hidden {
		return false
	}
	if before == nil {
		return true
	}
	for i in 0 ..< 12 {
		if rec[i] != before[i] {
			return false
		}
	}
	return true
}

@(export)
joints_word_f :: proc(w: u32) -> f32 {
	swapped := (w >> 24) | ((w >> 8) & 0x0000ff00) | ((w & 0x0000ff00) << 8) | ((w & 0x000000ff) << 24)
	return transmute(f32) swapped
}

@(export)
joints_f_word :: proc(f: f32) -> u32 {
	bits := transmute(u32) f
	swapped := (bits >> 24) | ((bits >> 8) & 0x0000ff00) | ((bits & 0x0000ff00) << 8) | ((bits & 0x000000ff) << 24)
	return swapped
}

@(export)
joints_blend :: proc(
	prev, cur: [^]u32,
	stale_flags: [^]u8,
	n: u32,
	cut_dist, t: f32,
	outp: [^]u32,
	blend: proc "c" (a, b, o: [^]f32, t: f32, ctx: rawptr),
	ctx: rawptr,
	cut: ^c.bool,
	cut_joint, shown: ^u32,
) {
	if cut == nil || cut_joint == nil || shown == nil {
		return
	}
	cut^ = false
	cut_joint^ = 0
	shown^ = 0
	if n > 0 && outp == nil {
		return
	}
	for m in 0 ..< n {
		base := int(m) * 12
		moved := false
		for k in 0 ..< 12 {
			if prev[base + k] != cur[base + k] {
				moved = true
				break
			}
		}
		stale := stale_flags != nil && stale_flags[m] != 0
		if !moved || stale {
			if moved {
				shown^ += 1
			}
			for k in 0 ..< 12 {
				outp[base + k] = cur[base + k]
			}
			continue
		}
		a, b_arr, o: [12]f32
		for k in 0 ..< 12 {
			a[k] = joints_word_f(prev[base + k])
			b_arr[k] = joints_word_f(cur[base + k])
		}
		dx := a[3] - b_arr[3]
		dy := a[7] - b_arr[7]
		dz := a[11] - b_arr[11]
		dist2 := dx * dx + dy * dy + dz * dz
		cut2 := cut_dist * cut_dist
		if !(dist2 <= cut2) {
			cut^ = true
			cut_joint^ = m
			return
		}
		blend(&a[0], &b_arr[0], &o[0], t, ctx)
		for k in 0 ..< 12 {
			outp[base + k] = joints_f_word(o[k])
		}
	}
}

@(export)
joints_blend_mtx :: proc(a, b, outp: [^]f32, t: f32) {
	if outp == nil {
		return
	}
	for k in 0 ..< 12 {
		av := f32(0)
		bv := f32(0)
		if a != nil {
			av = a[k]
		}
		if b != nil {
			bv = b[k]
		}
		outp[k] = interp_lerp_f(av, bv, t)
	}
}