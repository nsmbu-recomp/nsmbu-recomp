package host

import "core:c"

@(private="file")
gpu_bytes :: proc(s: cstring) -> [^]u8 {
	return ([^]u8)(s)
}

@(private="file")
gpu_cstring_len :: proc(s: cstring) -> int {
	if s == nil {
		return 0
	}
	b := gpu_bytes(s)
	n := 0
	for b[n] != 0 {
		n += 1
	}
	return n
}

@(private="file")
gpu_cstring_nonempty :: proc(s: cstring) -> bool {
	return s != nil && gpu_bytes(s)[0] != 0
}

@(private="file")
gpu_cstring_eq :: proc(a, b: cstring) -> bool {
	if a == nil && b == nil {
		return true
	}
	if a == nil || b == nil {
		return false
	}
	ab := gpu_bytes(a)
	bb := gpu_bytes(b)
	i := 0
	for {
		if ab[i] != bb[i] {
			return false
		}
		if ab[i] == 0 {
			return true
		}
		i += 1
	}
}

@(private="file")
gpu_cstring_eq_lit :: proc(s: cstring, lit: string) -> bool {
	if s == nil {
		return len(lit) == 0
	}
	b := gpu_bytes(s)
	i := 0
	for i < len(lit) {
		if b[i] == 0 {
			return false
		}
		if b[i] != lit[i] {
			return false
		}
		i += 1
	}
	return b[i] == 0
}

@(private="file")
gpu_fold_byte :: proc(b: u8) -> u8 {
	if b >= u8('A') && b <= u8('Z') {
		return b + u8('a' - 'A')
	}
	return b
}

@(private="file")
gpu_name_has :: proc(name, want: cstring) -> bool {
	if want == nil || gpu_bytes(want)[0] == 0 {
		return true
	}
	want_len := gpu_cstring_len(want)
	if want_len == 0 {
		return true
	}
	name_len := gpu_cstring_len(name)
	if name_len < want_len {
		return false
	}
	last_start := name_len - want_len
	for start in 0 ..= last_start {
		match := true
		for j in 0 ..< want_len {
			nb := u8(0)
			wb := u8(0)
			if name != nil {
				nb = gpu_bytes(name)[start + j]
			}
			if want != nil {
				wb = gpu_bytes(want)[j]
			}
			if gpu_fold_byte(nb) != gpu_fold_byte(wb) {
				match = false
				break
			}
		}
		if match {
			return true
		}
	}
	return false
}

@(private="file")
gpu_device_usable :: proc(unavailable: [^]cstring, i: int) -> bool {
	s := unavailable[i]
	if s == nil {
		return true
	}
	return gpu_bytes(s)[0] == 0
}

@(private="file")
gpu_first_ranked :: proc(
	kinds, ranks: [^]c.int,
	unavailable: [^]cstring,
	count: c.int,
	kind: c.int,
) -> c.int {
	for rank in 0 ..< 2 {
		for i in 0 ..< int(count) {
			if !gpu_device_usable(unavailable, i) {
				continue
			}
			if int(ranks[i]) != rank {
				continue
			}
			if kind >= 0 && int(kinds[i]) != int(kind) {
				continue
			}
			return c.int(i)
		}
	}
	return -1
}

@(private="file")
gpu_write_fallback_none_matched :: proc(fallback: [^]u8, fallback_cap: c.int, fallback_len: ^c.int) -> bool {
	lit := "The chosen GPU is not available"
	need := len(lit) + 1
	if fallback == nil {
		fallback_len^ = -1
		return false
	}
	if int(fallback_cap) < need {
		fallback_len^ = -1
		return false
	}
	for i in 0 ..< len(lit) {
		fallback[i] = lit[i]
	}
	fallback[len(lit)] = 0
	fallback_len^ = c.int(len(lit))
	return true
}

@(private="file")
gpu_write_fallback_unusable :: proc(
	fallback: [^]u8,
	fallback_cap: c.int,
	fallback_len: ^c.int,
	unavail: cstring,
) -> bool {
	prefix := "The chosen GPU is not available ("
	suffix := ")"
	u_len := gpu_cstring_len(unavail)
	need := len(prefix) + u_len + len(suffix) + 1
	if fallback == nil {
		fallback_len^ = -1
		return false
	}
	if int(fallback_cap) < need {
		fallback_len^ = -1
		return false
	}
	pos := 0
	for i in 0 ..< len(prefix) {
		fallback[pos] = prefix[i]
		pos += 1
	}
	for i in 0 ..< u_len {
		if unavail != nil {
			fallback[pos] = gpu_bytes(unavail)[i]
		}
		pos += 1
	}
	for i in 0 ..< len(suffix) {
		fallback[pos] = suffix[i]
		pos += 1
	}
	fallback[pos] = 0
	fallback_len^ = c.int(pos)
	return true
}

@(private="file")
gpu_prefer :: proc(
	kinds, ranks: [^]c.int,
	unavailable: [^]cstring,
	count: c.int,
	kind: c.int,
	why: c.int,
	index: ^c.int,
	reason: ^c.int,
) {
	idx := gpu_first_ranked(kinds, ranks, unavailable, count, kind)
	why_code := why
	if idx < 0 {
		idx = gpu_first_ranked(kinds, ranks, unavailable, count, -1)
		if idx >= 0 {
			if kind == 1 {
				why_code = 5
			} else {
				why_code = 4
			}
		}
	}
	if idx >= 0 {
		index^ = idx
		reason^ = why_code
	}
}

@(export)
gfx_choose_gpu :: proc(
	names: [^]cstring,
	identities: [^]cstring,
	unavailable: [^]cstring,
	kinds, ranks: [^]c.int,
	count: c.int,
	saved, env: cstring,
	index_out: ^c.int,
	reason_out: ^c.int,
	fallback: [^]u8,
	fallback_cap: c.int,
	fallback_len: ^c.int,
) {
	if index_out == nil || reason_out == nil || fallback_len == nil {
		return
	}

	if count > 0 {
		if names == nil ||
		   identities == nil ||
		   unavailable == nil ||
		   kinds == nil ||
		   ranks == nil {
			return
		}
	}

	index_out^ = -1
	reason_out^ = -1
	fallback_len^ = 0

	mode: cstring
	if gpu_cstring_nonempty(env) {
		mode = env
	} else if gpu_cstring_nonempty(saved) {
		mode = saved
	} else {
		mode = cstring("dedicated")
	}

	dedicated := gpu_cstring_eq_lit(mode, "dedicated") || gpu_cstring_eq_lit(mode, "discrete")
	integrated := gpu_cstring_eq_lit(mode, "integrated")
	env_empty := !gpu_cstring_nonempty(env)

	if dedicated {
		why: c.int = env_empty ? 0 : 3
		gpu_prefer(kinds, ranks, unavailable, count, 2, why, index_out, reason_out)
		return
	}
	if integrated {
		why: c.int = env_empty ? 1 : 3
		gpu_prefer(kinds, ranks, unavailable, count, 1, why, index_out, reason_out)
		return
	}

	selected: c.int = -1
	for i in 0 ..< int(count) {
		id := identities[i]
		if gpu_cstring_eq(id, mode) || gpu_name_has(names[i], mode) {
			selected = c.int(i)
			break
		}
	}

	if selected >= 0 && gpu_device_usable(unavailable, int(selected)) {
		index_out^ = selected
		if env_empty {
			reason_out^ = 2
		} else {
			reason_out^ = 3
		}
		return
	}

	if selected < 0 {
		if !gpu_write_fallback_none_matched(fallback, fallback_cap, fallback_len) {
			return
		}
	} else {
		unavail := unavailable[selected]
		if !gpu_write_fallback_unusable(fallback, fallback_cap, fallback_len, unavail) {
			return
		}
	}

	gpu_prefer(kinds, ranks, unavailable, count, 2, 0, index_out, reason_out)
}

@(export)
gfx_gpu_restart_pending :: proc(
	saved, active_identity: cstring,
	active_kind: c.int,
	have_discrete, have_integrated: c.bool,
	out: ^c.bool,
) {
	if out == nil {
		return
	}

	mode: cstring
	if gpu_cstring_nonempty(saved) {
		mode = saved
	} else {
		mode = cstring("dedicated")
	}

	if gpu_cstring_eq_lit(mode, "dedicated") || gpu_cstring_eq_lit(mode, "discrete") {
		out^ = have_discrete && active_kind != 2
		return
	}
	if gpu_cstring_eq_lit(mode, "integrated") {
		out^ = have_integrated && active_kind != 1
		return
	}
	out^ = !gpu_cstring_eq(mode, active_identity)
}