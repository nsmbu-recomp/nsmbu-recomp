package host

import "core:c"

rtl_mark :: proc(cp: c.uint32_t) -> bool {
	if cp >= 0x0591 && cp <= 0x05BD { return true }
	if cp == 0x05BF || cp == 0x05C1 || cp == 0x05C2 || cp == 0x05C4 || cp == 0x05C5 || cp == 0x05C7 {
		return true
	}
	if cp >= 0x0610 && cp <= 0x061A { return true }
	if cp >= 0x064B && cp <= 0x065F { return true }
	if cp == 0x0670 { return true }
	if cp >= 0x06D6 && cp <= 0x06DC { return true }
	if cp >= 0x06DF && cp <= 0x06E4 { return true }
	if cp == 0x06E7 || cp == 0x06E8 { return true }
	if cp >= 0x06EA && cp <= 0x06ED { return true }
	if cp == 0xFB1E { return true }
	return false
}

@(export)
rtl_joining_type :: proc(cp: c.uint32_t, out: ^c.uint8_t) {
	if out == nil {
		return
	}
	if cp >= 0x0621 && cp <= 0x064A {
		joins := [42]u8{
			0, 1, 1, 1, 1, 2, 1, 2, 1, 2, 2, 2, 2, 2, 1, 1, 1, 1, 2, 2, 2,
			2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 4, 2, 2, 2, 2, 2, 2, 2, 1, 2, 2,
		}
		out^ = joins[int(cp - 0x0621)]
		return
	}
	if rtl_mark(cp) && cp >= 0x0600 {
		out^ = 3
		return
	}
	extra_cp := [7]c.uint32_t{0x0671, 0x067E, 0x0686, 0x0698, 0x06A9, 0x06AF, 0x06CC}
	extra_join := [7]u8{1, 2, 2, 1, 2, 2, 2}
	for i in 0 ..< 7 {
		if extra_cp[i] == cp {
			out^ = extra_join[i]
			return
		}
	}
	out^ = 0
}

@(export)
rtl_presentation_form :: proc(cp: c.uint32_t, form: c.uint8_t, out: ^c.uint32_t) {
	if out == nil {
		return
	}
	first: c.uint32_t = 0
	join: u8 = 0
	if cp >= 0x0621 && cp <= 0x064A {
		forms := [42]c.uint32_t{
			0xFE80, 0xFE81, 0xFE83, 0xFE85, 0xFE87, 0xFE89, 0xFE8D, 0xFE8F, 0xFE93, 0xFE95, 0xFE99,
			0xFE9D, 0xFEA1, 0xFEA5, 0xFEA9, 0xFEAB, 0xFEAD, 0xFEAF, 0xFEB1, 0xFEB5, 0xFEB9, 0xFEBD,
			0xFEC1, 0xFEC5, 0xFEC9, 0xFECD, 0, 0, 0, 0, 0, 0, 0xFED1, 0xFED5, 0xFED9, 0xFEDD, 0xFEE1,
			0xFEE5, 0xFEE9, 0xFEED, 0xFEEF, 0xFEF1,
		}
		joins := [42]u8{
			0, 1, 1, 1, 1, 2, 1, 2, 1, 2, 2, 2, 2, 2, 1, 1, 1, 1, 2, 2, 2,
			2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 4, 2, 2, 2, 2, 2, 2, 2, 1, 2, 2,
		}
		i := int(cp - 0x0621)
		first = forms[i]
		join = joins[i]
		if cp == 0x0649 && (form == 2 || form == 3) {
			if form == 2 {
				out^ = 0xFBE8
			} else {
				out^ = 0xFBE9
			}
			return
		}
	} else {
		extra_cp := [7]c.uint32_t{0x0671, 0x067E, 0x0686, 0x0698, 0x06A9, 0x06AF, 0x06CC}
		extra_join := [7]u8{1, 2, 2, 1, 2, 2, 2}
		extra_forms := [7]c.uint32_t{0xFB50, 0xFB56, 0xFB7A, 0xFB8A, 0xFB8E, 0xFB92, 0xFBFC}
		for i in 0 ..< 7 {
			if extra_cp[i] == cp {
				first = extra_forms[i]
				join = extra_join[i]
				break
			}
		}
	}
	if first == 0 {
		out^ = 0
		return
	}
	n: c.uint8_t = 1
	if join == 2 {
		n = 4
	} else if join == 1 {
		n = 2
	}
	if form >= n {
		out^ = 0
		return
	}
	out^ = first + c.uint32_t(form)
}

@(export)
rtl_lam_alef :: proc(alef: c.uint32_t, final_form: c.bool, out: ^c.uint32_t) {
	if out == nil {
		return
	}
	base: c.uint32_t = 0
	if alef == 0x0622 {
		base = 0xFEF5
	} else if alef == 0x0623 {
		base = 0xFEF7
	} else if alef == 0x0625 {
		base = 0xFEF9
	} else if alef == 0x0627 {
		base = 0xFEFB
	} else {
		out^ = 0
		return
	}
	if final_form == true {
		out^ = base + 1
		return
	}
	out^ = base
}
