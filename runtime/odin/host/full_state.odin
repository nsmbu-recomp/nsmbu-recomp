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

header_u32 :: proc(p: [^]u8, at: int) -> u32 {
	return u32(p[at]) | u32(p[at + 1]) << 8 | u32(p[at + 2]) << 16 | u32(p[at + 3]) << 24
}

@(export)
save_read_header :: proc(legacy: [^]u8, have_tail: c.int, tail: [^]u8, out: [^]u8, out_n: c.int, why, ok: ^c.int) {
	if why != nil {
		why^ = 1
	}
	if ok != nil {
		ok^ = 0
	}
	if why == nil || ok == nil || legacy == nil || out == nil || out_n < 96 || (have_tail != 0 && tail == nil) {
		return
	}
	for i in 0 ..< int(out_n) {
		out[i] = 0
	}
	for i in 0 ..< 96 {
		out[i] = legacy[i]
	}
	magic := [8]u8{'N', 'S', 'M', 'B', 'U', 'S', 'A', 'V'}
	match := true
	for i in 0 ..< 8 {
		if legacy[i] != magic[i] {
			match = false
		}
	}
	if !match {
		why^ = 1
		return
	}
	size := header_u32(legacy, 12)
	full := u32(out_n)
	legacy_n := u32(96)
	if size != legacy_n && size != full {
		why^ = 2
		return
	}
	if size == full {
		if have_tail == 0 {
			why^ = 3
			return
		}
		for i in 96 ..< int(out_n) {
			out[i] = tail[i - 96]
		}
	}
	controller := header_u32(out, 96)
	reserved := header_u32(out, 100)
	if controller > 3 || reserved != 0 {
		why^ = 4
		return
	}
	why^ = 0
	ok^ = 1
}
