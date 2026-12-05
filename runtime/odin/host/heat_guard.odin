package host

import "core:c"

@(export)
heat_limits :: proc(device, setting: c.int, active: ^c.bool, pause, resume: ^f32) {
	if active == nil || pause == nil || resume == nil {
		return
	}
	if setting == 2 {
		active^ = false
		pause^ = 0
		resume^ = 0
		return
	}
	if device == 1 {
		active^ = true
		if setting == 1 {
			pause^ = 1.10
			resume^ = 1.00
		} else {
			pause^ = 1.00
			resume^ = 0.90
		}
		return
	}
	active^ = true
	if setting == 1 {
		pause^ = 0.90
		resume^ = 0.80
		return
	}
	pause^ = 0.72
	resume^ = 0.60
}
