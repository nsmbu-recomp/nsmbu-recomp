package host

import "core:c"

@(export)
shortcut_combo_edge :: proc(a, b, prev_a, prev_b: c.int, out: ^c.int) {
	if out == nil {
		return
	}
	now := a != 0 && b != 0
	prev := prev_a != 0 && prev_b != 0
	on := now && !prev
	out^ = 1 if on else 0
}
