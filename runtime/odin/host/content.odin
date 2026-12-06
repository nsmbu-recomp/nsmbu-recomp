package host

import "core:c"

@(export)
content_known_pack :: proc(text: [^]u8, n: c.int, out, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if out != nil {
		out^ = 0
	}
	if fail == nil || out == nil || n < 0 || int(n) > 4096 || (n > 0 && text == nil) {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	buf: [4096]u8
	for i in 0 ..< int(n) {
		c := text[i]
		if c >= 'A' && c <= 'Z' {
			c += 'a' - 'A'
		}
		buf[i] = c
	}
	names := [14]string {
		"permanent_3d.pack",
		"first_szs_permanent.pack",
		"szs_permanent0.pack",
		"szs_permanent1.pack",
		"szs_permanent2.pack",
		"permanent_2d_usenglish.pack",
		"permanent_2d_usfrench.pack",
		"permanent_2d_usspanish.pack",
		"permanent_2d_euenglish.pack",
		"permanent_2d_eufrench.pack",
		"permanent_2d_eugerman.pack",
		"permanent_2d_euitalian.pack",
		"permanent_2d_euspanish.pack",
		"permanent_2d_jpjapanese.pack",
	}
	for name in names {
		if len(name) != int(n) {
			continue
		}
		raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(name))
		match := true
		for i in 0 ..< int(n) {
			if buf[i] != raw[i] {
				match = false
			}
		}
		if match {
			out^ = 1
			return
		}
	}
}

@(export)
content_pack_language :: proc(text: [^]u8, n: c.int, out: [^]u8, out_cap: c.int, out_n, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if out_n != nil {
		out_n^ = 0
	}
	if fail == nil || out_n == nil || out == nil || out_cap < 32 || n < 0 || int(n) > 4096 || (n > 0 && text == nil) {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	buf: [4096]u8
	for i in 0 ..< int(n) {
		c := text[i]
		if c >= 'A' && c <= 'Z' {
			c += 'a' - 'A'
		}
		buf[i] = c
	}
	names := [9]string {
		"permanent_2d_usenglish.pack",
		"permanent_2d_usfrench.pack",
		"permanent_2d_usspanish.pack",
		"permanent_2d_euenglish.pack",
		"permanent_2d_eufrench.pack",
		"permanent_2d_eugerman.pack",
		"permanent_2d_euitalian.pack",
		"permanent_2d_euspanish.pack",
		"permanent_2d_jpjapanese.pack",
	}
	for name in names {
		if len(name) != int(n) {
			continue
		}
		raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(name))
		match := true
		for i in 0 ..< int(n) {
			if buf[i] != raw[i] {
				match = false
			}
		}
		if !match {
			continue
		}
		length := int(n) - 20
		if length < 0 || 15 + length > int(n) || length >= int(out_cap) {
			fail^ = 1
			return
		}
		for i in 0 ..< length {
			out[i] = buf[15 + i]
		}
		out_n^ = c.int(length)
		return
	}
}

@(export)
content_slug :: proc(text: [^]u8, n: c.int, out: [^]u8, out_cap: c.int, out_n, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if out_n != nil {
		out_n^ = 0
	}
	if fail == nil || out_n == nil || out == nil || out_cap < 56 || n < 0 || int(n) > 4096 || (n > 0 && text == nil) {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	buf: [4096]u8
	for i in 0 ..< int(n) {
		c := text[i]
		if c >= 'A' && c <= 'Z' {
			c += 'a' - 'A'
		}
		ok := (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_'
		if !ok {
			c = '-'
		}
		buf[i] = c
	}
	lo := 0
	hi := int(n)
	for lo < hi && buf[lo] == '-' {
		lo += 1
	}
	for hi > lo && buf[hi - 1] == '-' {
		hi -= 1
	}
	length := hi - lo
	if length > 55 {
		length = 55
	}
	for i in 0 ..< length {
		out[i] = buf[lo + i]
	}
	out_n^ = c.int(length)
}

@(export)
content_is_semver :: proc(text: [^]u8, n: c.int, out, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if out != nil {
		out^ = 0
	}
	if fail == nil || out == nil || n < 0 || int(n) > 4096 || (n > 0 && text == nil) {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	p := 0
	for part in 0 ..< 3 {
		end := int(n)
		if part < 2 {
			end = int(n)
			found := false
			for i in p ..< int(n) {
				if text[i] == '.' {
					end = i
					found = true
					break
				}
			}
			if !found {
				out^ = 0
				return
			}
		}
		if end <= p {
			out^ = 0
			return
		}
		for j in p ..< end {
			c := text[j]
			if c < '0' || c > '9' {
				out^ = 0
				return
			}
		}
		if part < 2 {
			p = end + 1
		} else {
			hit := end == int(n)
			out^ = 1 if hit else 0
			return
		}
	}
	out^ = 0
}

@(export)
content_id_ok :: proc(text: [^]u8, n: c.int, out, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if out != nil {
		out^ = 0
	}
	if fail == nil || out == nil || n < 0 || int(n) > 4096 || (n > 0 && text == nil) {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	if n == 0 || int(n) > 64 || text[0] == '.' {
		out^ = 0
		return
	}
	for i in 0 ..< int(n) {
		c := text[i]
		ok := (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.'
		if !ok {
			out^ = 0
			return
		}
	}
	out^ = 1
}

content_copy :: proc(src: [^]u8, a, b: int, dst: [^]u8, cap: c.int, n, fail: ^c.int) -> bool {
	length := b - a
	if length < 0 || dst == nil || n == nil || length >= int(cap) {
		if fail != nil {
			fail^ = 1
		}
		return false
	}
	for i in 0 ..< length {
		dst[i] = src[a + i]
	}
	n^ = c.int(length)
	return true
}

content_err :: proc(err: [^]u8, err_cap: c.int, err_n, fail: ^c.int, msg: string) {
	raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(msg))
	content_copy(raw, 0, len(msg), err, err_cap, err_n, fail)
}

@(export)
content_parse_definition :: proc(text: [^]u8, n: c.int, title_id: [^]u8, title_n: c.int, title_name: [^]u8, name_n: c.int, name: [^]u8, name_cap: c.int, name_out: ^c.int, desc: [^]u8, desc_cap: c.int, desc_out: ^c.int, ver: [^]u8, ver_cap: c.int, ver_out: ^c.int, ids: [^]u8, ids_cap: c.int, ids_out: ^c.int, err: [^]u8, err_cap: c.int, err_out, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if name_out != nil {
		name_out^ = 0
	}
	if desc_out != nil {
		desc_out^ = 0
	}
	if ver_out != nil {
		ver_out^ = 0
	}
	if ids_out != nil {
		ids_out^ = 0
	}
	if err_out != nil {
		err_out^ = 0
	}
	if fail == nil || err_out == nil || name_out == nil || desc_out == nil || ver_out == nil || ids_out == nil || n < 0 || int(n) > 16384 || title_n < 0 || name_n < 0 || (n > 0 && text == nil) {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	saw := false
	in_def := false
	got_name := false
	got_desc := false
	got_ver := false
	got_ids := false
	i := 0
	for i < int(n) {
		line_start := i
		for i < int(n) && text[i] != '\n' {
			i += 1
		}
		line_end := i
		if i < int(n) {
			i += 1
		}
		a := line_start
		b := line_end
		for a < b && (text[a] == ' ' || text[a] == '\t' || text[a] == '\r') {
			a += 1
		}
		for b > a && (text[b - 1] == ' ' || text[b - 1] == '\t' || text[b - 1] == '\r') {
			b -= 1
		}
		if a == b || text[a] == '#' {
			continue
		}
		if text[a] == '[' {
			close := -1
			for j in a ..< b {
				if text[j] == ']' {
					close = j
					break
				}
			}
			if close < 0 {
				content_err(err, err_cap, err_out, fail, "Malformed Cemu section")
				return
			}
			sa := a + 1
			sb := close
			for sa < sb && (text[sa] == ' ' || text[sa] == '\t' || text[sa] == '\r' || text[sa] == '\n') {
				sa += 1
			}
			for sb > sa && (text[sb - 1] == ' ' || text[sb - 1] == '\t' || text[sb - 1] == '\r' || text[sb - 1] == '\n') {
				sb -= 1
			}
			section := "definition"
			match := sb - sa == len(section)
			if match {
				raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(section))
				for k in 0 ..< len(section) {
					c := text[sa + k]
					if c >= 'A' && c <= 'Z' {
						c += 'a' - 'A'
					}
					if c != raw[k] {
						match = false
					}
				}
			}
			if !match {
				content_err(err, err_cap, err_out, fail, "Only Definition metadata is supported in file-only Cemu packs")
				return
			}
			if saw {
				content_err(err, err_cap, err_out, fail, "Multiple Cemu definitions")
				return
			}
			saw = true
			in_def = true
			continue
		}
		if !in_def {
			content_err(err, err_cap, err_out, fail, "Only Definition metadata is supported in file-only Cemu packs")
			return
		}
		eq := -1
		for j in line_start ..< line_end {
			if text[j] == '=' {
				eq = j
				break
			}
		}
		if eq < 0 {
			content_err(err, err_cap, err_out, fail, "Malformed Cemu rules assignment")
			return
		}
		ka := line_start
		kb := eq
		for ka < kb && (text[ka] == ' ' || text[ka] == '\t' || text[ka] == '\r' || text[ka] == '\n') {
			ka += 1
		}
		for kb > ka && (text[kb - 1] == ' ' || text[kb - 1] == '\t' || text[kb - 1] == '\r' || text[kb - 1] == '\n') {
			kb -= 1
		}
		va := eq + 1
		vb := line_end
		for va < vb && (text[va] == ' ' || text[va] == '\t' || text[va] == '\r' || text[va] == '\n') {
			va += 1
		}
		for vb > va && (text[vb - 1] == ' ' || text[vb - 1] == '\t' || text[vb - 1] == '\r' || text[vb - 1] == '\n') {
			vb -= 1
		}
		if vb - va >= 2 && text[va] == '"' && text[vb - 1] == '"' {
			va += 1
			vb -= 1
		}
		key := ""
		if kb - ka == 4 {
			key = "name"
		} else if kb - ka == 11 {
			key = "description"
		} else if kb - ka == 7 {
			key = "version"
		} else if kb - ka == 8 {
			key = "titleids"
		}
		if key == "" {
			continue
		}
		raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(key))
		same := true
		for k in 0 ..< len(key) {
			c := text[ka + k]
			if c >= 'A' && c <= 'Z' {
				c += 'a' - 'A'
			}
			if c != raw[k] {
				same = false
			}
		}
		if !same {
			continue
		}
		if key == "name" {
			if !content_copy(text, va, vb, name, name_cap, name_out, fail) {
				return
			}
			got_name = true
		} else if key == "description" {
			if !content_copy(text, va, vb, desc, desc_cap, desc_out, fail) {
				return
			}
			got_desc = true
		} else if key == "version" {
			if !content_copy(text, va, vb, ver, ver_cap, ver_out, fail) {
				return
			}
			got_ver = true
		} else if key == "titleids" {
			if !content_copy(text, va, vb, ids, ids_cap, ids_out, fail) {
				return
			}
			got_ids = true
		}
	}
	if !saw {
		content_err(err, err_cap, err_out, fail, "Only Definition metadata is supported in file-only Cemu packs")
		return
	}
	if !got_name {
		name_out^ = 0
	}
	if !got_desc {
		desc_out^ = 0
	}
	if !got_ver {
		ver_out^ = 0
	}
	if !got_ids {
		ids_out^ = 0
	}
	if got_ids && ids_out^ > 0 {
		z: [1024]u8
		idz: [128]u8
		if int(ids_out^) >= len(z) || int(title_n) >= len(idz) || title_id == nil && title_n > 0 || title_name == nil && name_n > 0 {
			fail^ = 1
			return
		}
		for k in 0 ..< int(ids_out^) {
			z[k] = ids[k]
		}
		z[ids_out^] = 0
		for k in 0 ..< int(title_n) {
			idz[k] = title_id[k]
		}
		idz[title_n] = 0
		hit: c.int = 0
		cemu_targets_title(cast(cstring)&z[0], cast(cstring)&idz[0], &hit)
		if hit == 0 {
			msg: [512]u8
			prefix := "Cemu pack does not target this version of the game ("
			mid := ", title "
			at := 0
			praw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(prefix))
			for k in 0 ..< len(prefix) {
				msg[at] = praw[k]
				at += 1
			}
			if title_name != nil {
				for k in 0 ..< int(name_n) {
					if at + 1 >= len(msg) {
						fail^ = 1
						return
					}
					msg[at] = title_name[k]
					at += 1
				}
			}
			mraw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(mid))
			for k in 0 ..< len(mid) {
				msg[at] = mraw[k]
				at += 1
			}
			if title_id != nil {
				for k in 0 ..< int(title_n) {
					if at + 1 >= len(msg) {
						fail^ = 1
						return
					}
					msg[at] = title_id[k]
					at += 1
				}
			}
			msg[at] = ')'
			at += 1
			if !content_copy(&msg[0], 0, at, err, err_cap, err_out, fail) {
				return
			}
		}
	}
}
