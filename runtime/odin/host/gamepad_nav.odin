package host

import "core:c"

@(export)
nav_pressed :: proc(active: c.int, value, previous: f32, out: ^c.int) {
	if out == nil {
		return
	}
	threshold: f32 = 0.5
	on := active != 0 && value > threshold && previous <= threshold
	out^ = 1 if on else 0
}
