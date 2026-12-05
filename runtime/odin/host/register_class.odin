package host

import "core:c"

@(export)
gx2_shader_irrelevant :: proc(reg: c.uint32_t, memo: c.int, out: ^c.int) {
	if out == nil {
		return
	}
	r := u32(reg)
	if memo != 0 {
		bases := [3]u32{0xE000, 0xE460, 0xE930}
		span := u32(7 * 18)
		for i in 0 ..< 3 {
			base := bases[i]
			if r >= base && r < base + span {
				word := (r - base) % 7
				if word == 2 || word == 3 {
					out^ = 1
					return
				}
			}
		}
	}
	if r >= 0xC000 && r < 0xC000 + 0x1000 {
		out^ = 1
		return
	}
	blocks := [3]u32{0xE7E0, 0xE250, 0xECB0}
	block := u32(7 * 16)
	for i in 0 ..< 3 {
		base := blocks[i]
		if r >= base && r < base + block {
			out^ = 1
			return
		}
	}
	if r >= 0xE8C0 && r < 0xE8C0 + block {
		w := (r - 0xE8C0) % 7
		if w == 2 {
			out^ = 0
			return
		}
		out^ = 1
		return
	}
	out^ = 0
}

@(export)
gx2_reg_changed :: proc(empty: c.int, mask, old, value: c.uint32_t, out: ^c.int) {
	if out == nil {
		return
	}
	if empty != 0 || (u32(old) ~ u32(value)) & u32(mask) != 0 {
		out^ = 1
		return
	}
	out^ = 0
}
