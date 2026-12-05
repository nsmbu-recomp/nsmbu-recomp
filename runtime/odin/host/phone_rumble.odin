package host

import "core:c"
import "core:c/libc"

@(export)
phone_rumble_parse :: proc(text: cstring, out: ^c.int) {
	if out == nil {
		return
	}
	if text == nil || libc.strcmp(text, "touch") == 0 || libc.strcmp(text, "1") == 0 {
		out^ = 1
		return
	}
	if libc.strcmp(text, "fallback") == 0 || libc.strcmp(text, "2") == 0 {
		out^ = 2
		return
	}
	out^ = 0
}

@(export)
phone_rumble_allowed :: proc(mode: c.int, touch, motor: c.bool, out: ^c.int) {
	if out == nil {
		return
	}
	on := mode != 0 && (touch == true || (mode == 2 && motor == false))
	out^ = 1 if on else 0
}

@(export)
phone_rumble_touch :: proc(controls, last: c.bool, out: ^c.int) {
	if out == nil {
		return
	}
	out^ = 1 if controls == true && last == true else 0
}
