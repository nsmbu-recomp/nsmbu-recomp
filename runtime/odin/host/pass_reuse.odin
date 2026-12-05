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