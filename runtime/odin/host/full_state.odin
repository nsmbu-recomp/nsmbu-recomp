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

@(export)
save_controller_label :: proc(mode: c.int, out: ^cstring) {
	if out == nil {
		return
	}
	if mode == 3 {
		text := "Wii Remote"
		out^ = cast(cstring)raw_data(text)
		return
	}
	if mode == 2 {
		text := "Pro Controller"
		out^ = cast(cstring)raw_data(text)
		return
	}
	if mode == 1 {
		text := "GamePad"
		out^ = cast(cstring)raw_data(text)
		return
	}
	out^ = cstring(&controller_blank[0])
}

controller_blank := [1]u8{0}
