package host

import "core:c"

@(export)
save_restored_pro :: proc(mode: c.int, current: c.bool, out: ^c.int) {
	if out == nil {
		return
	}
	on := current == true if mode == 0 else mode == 2
	out^ = 1 if on else 0
}
