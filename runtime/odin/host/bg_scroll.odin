package host

import "core:c"

@(export)
aspect_scroll_widen :: proc(left, right, center, kx: f32, oleft, oright, owidth: ^f32) {
	if oleft == nil || oright == nil || owidth == nil {
		return
	}
	oleft^ = left
	oright^ = right
	owidth^ = right - left
	if kx <= 1 {
		return
	}
	oleft^ = center + (left - center) * kx
	oright^ = center + (right - center) * kx
	owidth^ = oright^ - oleft^
}
