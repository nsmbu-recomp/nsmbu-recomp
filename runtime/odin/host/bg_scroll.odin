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

@(export)
aspect_scroll_should_widen :: proc(width, height, kx: f32, out: ^c.bool) {
	if out == nil {
		return
	}
	if !(height > 1) || !(width > 1) || !(kx > 1) {
		out^ = false
		return
	}
	aspect := width / height
	base := f32(16) / 9
	diff := aspect - base
	if diff < 0 {
		diff = -diff
	}
	out^ = c.bool(diff <= 0.02 * base)
}
