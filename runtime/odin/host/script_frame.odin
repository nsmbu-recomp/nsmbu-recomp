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
