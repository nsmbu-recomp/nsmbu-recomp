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

content_put :: proc(dst: [^]u8, at, cap: int, msg: string) -> int {
	if at < 0 || at + len(msg) > cap {
		return -1
	}
	if len(msg) == 0 {
		return at
	}
	raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(msg))
	for i in 0 ..< len(msg) {
		dst[at + i] = raw[i]
	}
	return at + len(msg)
}

content_put_bytes :: proc(dst: [^]u8, at, cap: int, src: [^]u8, a, b: int) -> int {
	n := b - a
	if at < 0 || n < 0 || src == nil && n > 0 || at + n > cap {
		return -1
	}
	for i in 0 ..< n {
		dst[at + i] = src[a + i]
	}
	return at + n
}

content_stem :: proc(text: [^]u8, n: int) -> (a, b: int) {
	end := n
	for end > 0 && text[end - 1] == '/' {
		end -= 1
	}
	start := end
	for start > 0 && text[start - 1] != '/' {
		start -= 1
	}
	dot := -1
	for i in start ..< end {
		if text[i] == '.' {
			dot = i
		}
	}
	if dot > start {
		end = dot
	}
	return start, end
}

content_parts :: proc(text: [^]u8, n: int, starts, ends: [^]int, cap: int, count: ^int, abs: ^bool) -> bool {
	count^ = 0
	abs^ = false
	if n > 0 && text != nil && text[0] == '/' {
		abs^ = true
	}
	i := 0
	for i < n {
		if text[i] == '/' {
			i += 1
			continue
		}
		start := i
		for i < n && text[i] != '/' {
			i += 1
		}
		if count^ >= cap {
			return false
		}
		starts[count^] = start
		ends[count^] = i
		count^ += 1
	}
	return true
}

content_part_eq :: proc(a: [^]u8, as, ae: int, b: [^]u8, bs, be: int) -> bool {
	if ae - as != be - bs {
		return false
	}
	for i in 0 ..< ae - as {
		if a[as + i] != b[bs + i] {
			return false
		}
	}
	return true
}

@(export)
content_manifest :: proc(stage: [^]u8, stage_n: c.int, folder: [^]u8, folder_n: c.int, dir: [^]u8, dir_n: c.int, def_name: [^]u8, def_name_n: c.int, def_desc: [^]u8, def_desc_n: c.int, def_ver: [^]u8, def_ver_n: c.int, mapped: [^]u8, mapped_n: c.int, ignored: [^]u8, ignored_n: c.int, name: [^]u8, name_cap: c.int, name_out: ^c.int, id: [^]u8, id_cap: c.int, id_out: ^c.int, ver: [^]u8, ver_cap: c.int, ver_out: ^c.int, desc: [^]u8, desc_cap: c.int, desc_out: ^c.int, rel: [^]u8, rel_cap: c.int, rel_out: ^c.int, err: [^]u8, err_cap: c.int, err_out, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if name_out != nil {
		name_out^ = 0
	}
	if id_out != nil {
		id_out^ = 0
	}
	if ver_out != nil {
		ver_out^ = 0
	}
	if desc_out != nil {
		desc_out^ = 0
	}
	if rel_out != nil {
		rel_out^ = 0
	}
	if err_out != nil {
		err_out^ = 0
	}
	if fail == nil || name_out == nil || id_out == nil || ver_out == nil || desc_out == nil || rel_out == nil || err_out == nil || stage_n < 0 || folder_n < 0 || dir_n < 0 || def_name_n < 0 || def_desc_n < 0 || def_ver_n < 0 || mapped_n < 0 || ignored_n < 0 || int(stage_n) > 4096 || int(folder_n) > 4096 || int(dir_n) > 4096 || int(def_name_n) > 4096 || int(def_desc_n) > 4096 || int(def_ver_n) > 4096 || int(mapped_n) > 4096 || int(ignored_n) > 4096 {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	blank: [1]u8
	stage_b: [^]u8 = cast([^]u8)&blank[0]
	if stage_n > 0 {
		stage_b = stage
	}
	folder_b: [^]u8 = cast([^]u8)&blank[0]
	if folder_n > 0 {
		folder_b = folder
	}
	dir_b: [^]u8 = cast([^]u8)&blank[0]
	if dir_n > 0 {
		dir_b = dir
	}
	sa, sb := content_stem(folder_b, int(folder_n))
	use_name := def_name_n > 0
	na := 0
	nb := int(def_name_n)
	name_src := def_name
	if !use_name {
		na = sa
		nb = sb
		name_src = folder_b
	}
	if nb - na <= 0 {
		content_err(err, err_cap, err_out, fail, "Missing mod name")
		return
	}
	if nb - na > 128 {
		nb = na + 128
	}
	if !content_copy(name_src, na, nb, name, name_cap, name_out, fail) {
		return
	}
	stem_same := sb - sa == int(folder_n)
	if stem_same {
		for i in 0 ..< int(folder_n) {
			if folder_b[sa + i] != folder_b[i] {
				stem_same = false
			}
		}
	}
	id_hit: c.int = 0
	id_fail: c.int = 0
	content_id_ok(folder_b, folder_n, &id_hit, &id_fail)
	if id_fail != 0 {
		fail^ = 1
		return
	}
	if !stem_same || id_hit == 0 {
		slug_buf: [56]u8
		slug_n: c.int = 0
		slug_fail: c.int = 0
		content_slug(name, name_out^, cast([^]u8)&slug_buf[0], 56, &slug_n, &slug_fail)
		if slug_fail != 0 || slug_n < 0 {
			fail^ = 1
			return
		}
		if slug_n == 0 {
			content_err(err, err_cap, err_out, fail, "Missing mod name")
			return
		}
		at := content_put(id, 0, int(id_cap), "content.")
		at = content_put_bytes(id, at, int(id_cap), &slug_buf[0], 0, int(slug_n))
		if at < 0 {
			fail^ = 1
			return
		}
		id_out^ = c.int(at)
	} else if !content_copy(folder_b, 0, int(folder_n), id, id_cap, id_out, fail) {
		return
	}
	ver_hit: c.int = 0
	ver_fail: c.int = 0
	ver_src := &blank[0]
	if def_ver_n > 0 {
		ver_src = def_ver
	}
	if def_ver_n > 0 {
		content_is_semver(ver_src, def_ver_n, &ver_hit, &ver_fail)
		if ver_fail != 0 {
			fail^ = 1
			return
		}
	}
	if def_ver_n > 0 && ver_hit != 0 {
		if !content_copy(ver_src, 0, int(def_ver_n), ver, ver_cap, ver_out, fail) {
			return
		}
	} else {
		fallback := "1.0.0"
		if !content_copy(([^]u8)(cast(uintptr)cast(rawptr)raw_data(fallback)), 0, len(fallback), ver, ver_cap, ver_out, fail) {
			return
		}
	}
	body: [16384]u8
	at := 0
	if def_desc_n > 0 {
		at = content_put_bytes(&body[0], at, len(body), def_desc, 0, int(def_desc_n))
	}
	if def_ver_n > 0 && ver_hit == 0 {
		if at > 0 {
			at = content_put(&body[0], at, len(body), " ")
		}
		at = content_put(&body[0], at, len(body), "Cemu pack version ")
		at = content_put_bytes(&body[0], at, len(body), ver_src, 0, int(def_ver_n))
		at = content_put(&body[0], at, len(body), ".")
	}
	if at == 0 {
		at = content_put(&body[0], at, len(body), "Imported local content replacement. Requires restart. Model and archive compatibility must be checked in game.")
	}
	if mapped_n > 0 {
		at = content_put(&body[0], at, len(body), " Loose files placed at: ")
		at = content_put_bytes(&body[0], at, len(body), mapped, 0, int(mapped_n))
		at = content_put(&body[0], at, len(body), ".")
	}
	if ignored_n > 0 {
		at = content_put(&body[0], at, len(body), " Not used: ")
		at = content_put_bytes(&body[0], at, len(body), ignored, 0, int(ignored_n))
		at = content_put(&body[0], at, len(body), ".")
	}
	if at < 0 || !content_copy(&body[0], 0, at, desc, desc_cap, desc_out, fail) {
		if at < 0 && fail^ == 0 {
			fail^ = 1
		}
		return
	}
	ss: [32]int
	se: [32]int
	ds: [32]int
	de: [32]int
	sc: int
	dc: int
	sabs: bool
	dabs: bool
	if !content_parts(stage_b, int(stage_n), cast([^]int)&ss[0], cast([^]int)&se[0], 32, &sc, &sabs) || !content_parts(dir_b, int(dir_n), cast([^]int)&ds[0], cast([^]int)&de[0], 32, &dc, &dabs) {
		fail^ = 1
		return
	}
	if sabs != dabs {
		rel_out^ = 0
		return
	}
	common := 0
	for common < sc && common < dc && content_part_eq(stage_b, ss[common], se[common], dir_b, ds[common], de[common]) {
		common += 1
	}
	rel_buf: [4096]u8
	rat := 0
	if common == sc && common == dc {
		rat = content_put(&rel_buf[0], rat, len(rel_buf), ".")
	} else {
		first := true
		for up in common ..< sc {
			if !first {
				rat = content_put(&rel_buf[0], rat, len(rel_buf), "/")
			}
			first = false
			rat = content_put(&rel_buf[0], rat, len(rel_buf), "..")
		}
		for i in common ..< dc {
			if !first {
				rat = content_put(&rel_buf[0], rat, len(rel_buf), "/")
			}
			first = false
			rat = content_put_bytes(&rel_buf[0], rat, len(rel_buf), dir_b, ds[i], de[i])
		}
	}
	if rat < 0 || !content_copy(&rel_buf[0], 0, rat, rel, rel_cap, rel_out, fail) {
		if rat < 0 && fail^ == 0 {
			fail^ = 1
		}
		return
	}
}

@(export)
content_under_ignored :: proc(root: [^]u8, root_n: c.int, path: [^]u8, path_n: c.int, out, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if out != nil {
		out^ = 0
	}
	if fail == nil || out == nil || root_n < 0 || path_n < 0 || int(root_n) > 4096 || int(path_n) > 4096 || (root_n > 0 && root == nil) || (path_n > 0 && path == nil) {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	blank: [1]u8
	root_b: [^]u8 = cast([^]u8)&blank[0]
	path_b: [^]u8 = cast([^]u8)&blank[0]
	if root_n > 0 {
		root_b = root
	}
	if path_n > 0 {
		path_b = path
	}
	rs: [32]int
	re: [32]int
	ps: [32]int
	pe: [32]int
	rc: int
	pc: int
	rabs: bool
	pabs: bool
	if !content_parts(root_b, int(root_n), cast([^]int)&rs[0], cast([^]int)&re[0], 32, &rc, &rabs) || !content_parts(path_b, int(path_n), cast([^]int)&ps[0], cast([^]int)&pe[0], 32, &pc, &pabs) {
		fail^ = 1
		return
	}
	if rabs != pabs {
		out^ = 0
		return
	}
	common := 0
	for common < rc && common < pc && content_part_eq(root_b, rs[common], re[common], path_b, ps[common], pe[common]) {
		common += 1
	}
	for i in common ..< pc {
		a := ps[i]
		b := pe[i]
		if b - a != 4 {
			continue
		}
		meta := "meta"
		raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(meta))
		match := true
		for k in 0 ..< 4 {
			c := path_b[a + k]
			if c >= 'A' && c <= 'Z' {
				c += 'a' - 'A'
			}
			if c != raw[k] {
				match = false
			}
		}
		if match {
			out^ = 1
			return
		}
	}
	out^ = 0
}

@(export)
content_trim :: proc(text: [^]u8, n: c.int, out: [^]u8, out_cap: c.int, out_n, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if out_n != nil {
		out_n^ = 0
	}
	if fail == nil || out_n == nil || out == nil || n < 0 || int(n) > 4096 || int(n) >= int(out_cap) || (n > 0 && text == nil) {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	a := 0
	b := int(n)
	for a < b && (text[a] == ' ' || text[a] == '\t' || text[a] == '\r' || text[a] == '\n') {
		a += 1
	}
	if a == b {
		out_n^ = 0
		return
	}
	for b > a && (text[b - 1] == ' ' || text[b - 1] == '\t' || text[b - 1] == '\r' || text[b - 1] == '\n') {
		b -= 1
	}
	for i in 0 ..< b - a {
		out[i] = text[a + i]
	}
	out_n^ = c.int(b - a)
}

@(export)
content_unquote :: proc(text: [^]u8, n: c.int, out: [^]u8, out_cap: c.int, out_n, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if out_n != nil {
		out_n^ = 0
	}
	if fail == nil || out_n == nil || out == nil || n < 0 || int(n) > 4096 || (n > 0 && text == nil) {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	tmp: [4096]u8
	got: c.int = 0
	inner: c.int = 0
	content_trim(text, n, cast([^]u8)&tmp[0], 4097, &got, &inner)
	if inner != 0 || got < 0 || int(got) > len(tmp) {
		fail^ = 1
		return
	}
	a := 0
	b := int(got)
	if b - a >= 2 && tmp[a] == '"' && tmp[b - 1] == '"' {
		a += 1
		b -= 1
	}
	if b - a >= int(out_cap) {
		fail^ = 1
		return
	}
	for i in 0 ..< b - a {
		out[i] = tmp[a + i]
	}
	out_n^ = c.int(b - a)
}

@(export)
content_lower :: proc(text: [^]u8, n: c.int, out: [^]u8, out_cap: c.int, out_n, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if out_n != nil {
		out_n^ = 0
	}
	if fail == nil || out_n == nil || out == nil || n < 0 || int(n) > 4096 || int(n) >= int(out_cap) || (n > 0 && text == nil) {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	for i in 0 ..< int(n) {
		c := text[i]
		if c >= 'A' && c <= 'Z' {
			c += 'a' - 'A'
		}
		out[i] = c
	}
	out_n^ = n
}
