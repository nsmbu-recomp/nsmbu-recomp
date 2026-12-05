package host

import "core:c"
import "core:c/libc"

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

@(export)
heat_next_paused :: proc(paused: c.bool, headroom: f32, active: c.bool, pause, resume: f32, out: ^c.bool) {
	if out == nil {
		return
	}
	if active != true {
		out^ = false
		return
	}
	if headroom != headroom {
		out^ = paused
		return
	}
	if paused != true {
		out^ = c.bool(headroom >= pause)
		return
	}
	out^ = c.bool(!(headroom < resume))
}

@(export)
heat_parse :: proc(text: cstring, out: ^c.int) {
	if out == nil {
		return
	}
	if text == nil {
		out^ = 0
		return
	}
	if libc.strcmp(text, "relaxed") == 0 || libc.strcmp(text, "1") == 0 {
		out^ = 1
		return
	}
	if libc.strcmp(text, "off") == 0 || libc.strcmp(text, "2") == 0 {
		out^ = 2
		return
	}
	out^ = 0
}

@(export)
heat_name :: proc(setting: c.int, out: ^cstring) {
	if out == nil {
		return
	}
	if setting == 1 {
		out^ = "relaxed"
		return
	}
	if setting == 2 {
		out^ = "off"
		return
	}
	out^ = "normal"
}

@(export)
heat_to_device :: proc(value: c.int, out: ^c.int) {
	if out == nil {
		return
	}
	if value == 1 {
		out^ = 1
		return
	}
	out^ = 0
}

@(export)
heat_to_setting :: proc(value: c.int, out: ^c.int) {
	if out == nil {
		return
	}
	if value == 1 {
		out^ = 1
		return
	}
	if value == 2 {
		out^ = 2
		return
	}
	out^ = 0
}
