package host

import "core:c"

pixel_ident :: proc(ch: u8) -> bool {
	digit := ch >= '0' && ch <= '9'
	upper := ch >= 'A' && ch <= 'Z'
	lower := ch >= 'a' && ch <= 'z'
	return digit || upper || lower || ch == '_'
}

pixel_space :: proc(ch: u8) -> bool {
	return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f'
}

pixel_find :: proc(raw: [^]u8, n, from: int) -> int {
	needle := "layout"
	if from < 0 || n-from < len(needle) {
		return -1
	}
	last := n - len(needle)
	for i in from ..= last {
		match := true
		for j in 0 ..< len(needle) {
			if raw[i+j] != needle[j] {
				match = false
				break
			}
		}
		if match {
			return i
		}
	}
	return -1
}

pixel_skip_space :: proc(raw: [^]u8, n: int, at: ^int) {
	for at^ < n && pixel_space(raw[at^]) {
		at^ += 1
	}
}

pixel_word :: proc(raw: [^]u8, n: int, at: ^int) -> (begin, length: int) {
	begin = at^
	for at^ < n && pixel_ident(raw[at^]) {
		at^ += 1
	}
	return begin, at^ - begin
}

pixel_same :: proc(raw: [^]u8, at, length: int, text: string) -> bool {
	if length != len(text) {
		return false
	}
	bytes := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(text))
	for i in 0 ..< length {
		if raw[at+i] != bytes[i] {
			return false
		}
	}
	return true
}

pixel_qualifier :: proc(raw: [^]u8, at, length: int) -> bool {
	return pixel_same(raw, at, length, "flat") || pixel_same(raw, at, length, "noperspective") || pixel_same(raw, at, length, "smooth") || pixel_same(raw, at, length, "centroid")
}

cemu_lower :: proc(ch: u8) -> u8 {
	if ch >= 'A' && ch <= 'Z' {
		return ch + 32
	}
	return ch
}

cemu_skip_id :: proc(ch: u8) -> bool {
	return ch == ' ' || ch == '\t' || ch == '\r' || ch == '"'
}

@(export)
cemu_targets_title :: proc(titleids, title: cstring, out: ^c.int) {
	if out == nil {
		return
	}
	out^ = 0
	want: [64]u8
	want_n := 0
	if title != nil {
		raw := ([^]u8)(cast(uintptr)cast(rawptr)title)
		for raw[want_n] != 0 {
			if want_n >= len(want) {
				return
			}
			want[want_n] = cemu_lower(raw[want_n])
			want_n += 1
		}
	}
	ids: [^]u8 = nil
	ids_n := 0
	if titleids != nil {
		ids = ([^]u8)(cast(uintptr)cast(rawptr)titleids)
		for ids[ids_n] != 0 {
			ids_n += 1
		}
	}
	start := 0
	for start <= ids_n {
		end := ids_n
		for i in start ..< ids_n {
			if ids[i] == ',' {
				end = i
				break
			}
		}
		id: [64]u8
		id_n := 0
		overflow := false
		for i in start ..< end {
			if cemu_skip_id(ids[i]) {
				continue
			}
			if id_n >= len(id) {
				overflow = true
				break
			}
			id[id_n] = cemu_lower(ids[i])
			id_n += 1
		}
		if !overflow && id_n > 0 && id_n == want_n {
			same := true
			for i in 0 ..< id_n {
				if id[i] != want[i] {
					same = false
					break
				}
			}
			if same {
				out^ = 1
				return
			}
		}
		start = end + 1
	}
}

@(export)
cemu_pixel_inputs :: proc(source: cstring, values: [^]cstring, out: [^]u8, cap: c.int, out_n: ^c.int) {
	if out_n != nil {
		out_n^ = -1
	}
	if out == nil || out_n == nil || cap < 1 {
		return
	}
	limit := int(cap)
	if limit > 8192 {
		limit = 8192
	}
	work: [8192]u8
	n := 0
	if source != nil {
		raw := ([^]u8)(cast(uintptr)cast(rawptr)source)
		for raw[n] != 0 {
			if n+1 >= limit {
				return
			}
			work[n] = raw[n]
			n += 1
		}
	}
	search := 0
	for {
		start := pixel_find(&work[0], n, search)
		if start < 0 {
			break
		}
		if start > 0 && pixel_ident(work[start-1]) {
			search = start + 1
			continue
		}
		at := start + 6
		pixel_skip_space(&work[0], n, &at)
		if at >= n || work[at] != '(' {
			search = start + 1
			continue
		}
		at += 1
		pixel_skip_space(&work[0], n, &at)
		word_at, word_n := pixel_word(&work[0], n, &at)
		if !pixel_same(&work[0], word_at, word_n, "location") {
			search = start + 1
			continue
		}
		pixel_skip_space(&work[0], n, &at)
		if at >= n || work[at] != '=' {
			search = start + 1
			continue
		}
		at += 1
		pixel_skip_space(&work[0], n, &at)
		digits := at
		for at < n && work[at] >= '0' && work[at] <= '9' {
			at += 1
		}
		if at == digits || at-digits > 2 {
			search = start + 1
			continue
		}
		location := 0
		for i in digits ..< at {
			location = location*10 + int(work[i]-'0')
		}
		pixel_skip_space(&work[0], n, &at)
		if at >= n || work[at] != ')' || location >= 32 || values == nil || values[location] == nil {
			search = start + 1
			continue
		}
		at += 1
		input := false
		type_at := 0
		type_n := 0
		name_at := 0
		name_n := 0
		for {
			pixel_skip_space(&work[0], n, &at)
			token_at, token_n := pixel_word(&work[0], n, &at)
			if pixel_qualifier(&work[0], token_at, token_n) {
				continue
			}
			if !input && pixel_same(&work[0], token_at, token_n, "in") {
				input = true
				continue
			}
			type_at = token_at
			type_n = token_n
			pixel_skip_space(&work[0], n, &at)
			name_at, name_n = pixel_word(&work[0], n, &at)
			break
		}
		pixel_skip_space(&work[0], n, &at)
		if !input || !pixel_same(&work[0], type_at, type_n, "vec4") || name_n == 0 || at >= n || work[at] != ';' {
			search = start + 1
			continue
		}
		value := values[location]
		value_raw := ([^]u8)(cast(uintptr)cast(rawptr)value)
		value_n := 0
		for value_raw[value_n] != 0 {
			value_n += 1
		}
		name: [128]u8
		if name_n > len(name) {
			return
		}
		for i in 0 ..< name_n {
			name[i] = work[name_at+i]
		}
		prefix := "const vec4 "
		suffix := " = "
		repl_n := len(prefix) + name_n + len(suffix) + value_n + 1
		tail := at + 1
		next_n := start + repl_n + (n - tail)
		if next_n > limit {
			return
		}
		next: [8192]u8
		for i in 0 ..< start {
			next[i] = work[i]
		}
		used := start
		prefix_raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(prefix))
		for i in 0 ..< len(prefix) {
			next[used] = prefix_raw[i]
			used += 1
		}
		for i in 0 ..< name_n {
			next[used] = name[i]
			used += 1
		}
		suffix_raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(suffix))
		for i in 0 ..< len(suffix) {
			next[used] = suffix_raw[i]
			used += 1
		}
		for i in 0 ..< value_n {
			next[used] = value_raw[i]
			used += 1
		}
		next[used] = ';'
		used += 1
		for i in tail ..< n {
			next[used] = work[i]
			used += 1
		}
		for i in 0 ..< used {
			work[i] = next[i]
		}
		n = used
		search = start + 1
	}
	if n > int(cap) {
		return
	}
	for i in 0 ..< n {
		out[i] = work[i]
	}
	out_n^ = c.int(n)
}
