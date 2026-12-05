package host

import "core:c"

@(export)
mobile_desktop_scale :: proc(density: f32, window_height: f32, out: ^f32) {
	if out == nil {
		return
	}
	m := density
	if 1 > m {
		m = 1
	}
	h := window_height / 820
	if h > m {
		m = h
	}
	out^ = m
}
