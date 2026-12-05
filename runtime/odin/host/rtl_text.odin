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
