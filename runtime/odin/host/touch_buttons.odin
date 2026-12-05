package host

import "core:c"

@(export)
touch_buttons_visible :: proc(mode: c.int, controller, revealed: c.bool, out: ^c.int) {
	if out == nil {
		return
	}
	on := revealed == true || mode == 1 || (mode == 0 && controller == false)
	out^ = 1 if on else 0
}
