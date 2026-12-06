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

ProfFast :: proc "c" (reg: u32) -> c.int
KeyMask :: proc "c" (reg: u32, mask: ^u32) -> c.int

@(export)
gx2_reg_build :: proc(memo, has_mask: c.int, irr, fast_bits: [^]u8, bits: [^]u32, bits_n, fail: ^c.int, fast: ProfFast, mask: KeyMask) {
	if fail != nil {
		fail^ = 0
	}
	if bits_n != nil {
		bits_n^ = 0
	}
	if fail == nil || bits_n == nil || irr == nil || fast_bits == nil || fast == nil || (has_mask != 0 && (bits == nil || mask == nil)) {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	n := 0x10000
	for r in 0 ..< n {
		flag: c.int = 0
		gx2_shader_irrelevant(c.uint32_t(r), memo, &flag)
		on := flag != 0
		irr[r] = 1 if on else 0
		quick := fast(u32(r)) != 0
		fast_bits[r] = 1 if quick else 0
		if has_mask != 0 {
			m: u32 = 0xFFFFFFFF
			if mask(u32(r), &m) == 0 {
				m = 0xFFFFFFFF
			}
			bits[r] = m
		}
	}
	if has_mask != 0 {
		bits_n^ = c.int(n)
	}
}
