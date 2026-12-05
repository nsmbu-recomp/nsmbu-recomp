package host

import "core:c"

@(export)
script_rebase :: proc(tv: c.uint64_t, align_tv: c.int64_t, out: ^c.uint64_t) {
	if out == nil {
		return
	}
	if align_tv < 0 || tv < c.uint64_t(align_tv) {
		out^ = tv
		return
	}
	out^ = tv - c.uint64_t(align_tv) + 1800
}

@(export)
script_enabled_value :: proc(text: cstring, out: ^c.int) {
	if out == nil {
		return
	}
	if text == nil {
		out^ = 0
		return
	}
	bytes := ([^]u8)(cast(uintptr)cast(rawptr)text)
	if bytes[0] == 0 || (bytes[0] == '0' && bytes[1] == 0) {
		out^ = 0
		return
	}
	out^ = 1
}
