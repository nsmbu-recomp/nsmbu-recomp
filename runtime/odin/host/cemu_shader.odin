package host

import "core:c"

Shader_Type :: struct {
	used: bool,
	n:    int,
	words: [16]u32,
}

Shader_Const :: struct {
	used: bool,
	n:    int,
	words: [8]u32,
}

Shader_Deco :: struct {
	used:   bool,
	id:     u32,
	member: u32,
	kind:   u32,
	n:      int,
	args:   [4]u32,
}

Shader_Var :: struct {
	used:    bool,
	id:      u32,
	type:    u32,
	storage: u32,
}

Shader_Sig :: struct {
	key:     [64]u8,
	key_n:   int,
	body:    [384]u8,
	body_n:  int,
}

Shader_Mod :: struct {
	types:    [64]Shader_Type,
	consts:   [64]Shader_Const,
	decos:    [48]Shader_Deco,
	members:  [48]Shader_Deco,
	vars:     [16]Shader_Var,
	deco_n:   int,
	member_n: int,
	var_n:    int,
	sigs:     [16]Shader_Sig,
	sig_n:    int,
	invalid:  bool,
	overflow: bool,
}

shader_put :: proc(buf: [^]u8, cap: int, used: ^int, ch: u8) -> bool {
	if used^ >= cap {
		return false
	}
	buf[used^] = ch
	used^ += 1
	return true
}

shader_put_u32 :: proc(buf: [^]u8, cap: int, used: ^int, value: u32) -> bool {
	tmp: [16]u8
	n := 0
	x := value
	if x == 0 {
		tmp[0] = '0'
		n = 1
	} else {
		for x > 0 && n < len(tmp) {
			tmp[n] = u8('0' + (x % 10))
			n += 1
			x /= 10
		}
	}
	i := n - 1
	for i >= 0 {
		if !shader_put(buf, cap, used, tmp[i]) {
			return false
		}
		i -= 1
	}
	return true
}

shader_layout_kind :: proc(kind: u32) -> bool {
	return kind == 2 || kind == 3 || kind == 4 || kind == 5 || kind == 6 || kind == 7 || kind == 35
}

shader_emit_layout :: proc(buf: [^]u8, cap: int, used: ^int, items: []Shader_Deco) -> bool {
	order: [8]int
	n := 0
	for i in 0 ..< len(items) {
		if !items[i].used || !shader_layout_kind(items[i].kind) {
			continue
		}
		if n >= len(order) {
			return false
		}
		order[n] = i
		n += 1
	}
	for i in 0 ..< n {
		for j in i + 1 ..< n {
			if items[order[j]].kind < items[order[i]].kind {
				swap := order[i]
				order[i] = order[j]
				order[j] = swap
			}
		}
	}
	for i in 0 ..< n {
		item := items[order[i]]
		if !shader_put(buf, cap, used, 'd') || !shader_put_u32(buf, cap, used, item.kind) || !shader_put(buf, cap, used, ':') {
			return false
		}
		for a in 0 ..< item.n {
			if !shader_put_u32(buf, cap, used, item.args[a]) || !shader_put(buf, cap, used, ',') {
				return false
			}
		}
	}
	return true
}

shader_type :: proc(m: ^Shader_Mod, id: u32, depth: int, buf: [^]u8, cap: int, used: ^int) -> bool {
	if depth > 32 || id >= 64 || !m.types[id].used || m.types[id].n < 1 {
		m.invalid = true
		return false
	}
	op := m.types[id].words[0]
	if !shader_put_u32(buf, cap, used, op) || !shader_put(buf, cap, used, '(') {
		m.overflow = true
		return false
	}
	for i in 1 ..< m.types[id].n {
		arg := m.types[id].words[i]
		ref := false
		if op == 23 || op == 24 || op == 25 || op == 27 || op == 28 || op == 29 {
			ref = i == 1
		} else if op == 30 {
			ref = true
		} else if op == 32 {
			ref = i == 2
		}
		if ref {
			if !shader_type(m, arg, depth + 1, buf, cap, used) {
				return false
			}
		} else if op == 28 && i == 2 {
			if arg >= 64 || !m.consts[arg].used {
				m.invalid = true
				return false
			}
			for c in 0 ..< m.consts[arg].n {
				if !shader_put_u32(buf, cap, used, m.consts[arg].words[c]) || !shader_put(buf, cap, used, ',') {
					m.overflow = true
					return false
				}
			}
		} else if !shader_put_u32(buf, cap, used, arg) {
			m.overflow = true
			return false
		}
		if op == 30 {
			found: [8]Shader_Deco
			count := 0
			for item, idx in m.members {
				if item.used && item.id == id && item.member == u32(i - 1) {
					if count >= len(found) {
						m.overflow = true
						return false
					}
					found[count] = m.members[idx]
					count += 1
				}
			}
			if !shader_emit_layout(buf, cap, used, found[:count]) {
				m.overflow = true
				return false
			}
		}
		if !shader_put(buf, cap, used, ';') {
			m.overflow = true
			return false
		}
	}
	if !shader_put(buf, cap, used, ')') {
		m.overflow = true
		return false
	}
	found: [8]Shader_Deco
	count := 0
	for item, idx in m.decos {
		if item.used && item.id == id {
			if count >= len(found) {
				m.overflow = true
				return false
			}
			found[count] = m.decos[idx]
			count += 1
		}
	}
	if !shader_emit_layout(buf, cap, used, found[:count]) {
		m.overflow = true
		return false
	}
	return !m.invalid && !m.overflow
}

shader_add_deco :: proc(items: []Shader_Deco, used: ^int, id, member, kind: u32, words: [^]u32, at, n: int) -> bool {
	if n < 0 || used^ >= len(items) || n > 4 {
		return false
	}
	item := &items[used^]
	item.used = true
	item.id = id
	item.member = member
	item.kind = kind
	item.n = n
	for i in 0 ..< n {
		item.args[i] = words[at + i]
	}
	used^ += 1
	return true
}

shader_build :: proc(words: [^]u32, count: int, m: ^Shader_Mod) {
	if words == nil || count < 5 || words[0] != 0x07230203 {
		m.invalid = true
		return
	}
	pos := 5
	for pos < count {
		word := words[pos]
		n := int(word >> 16)
		op := word & 0xffff
		if n == 0 || pos + n > count {
			m.invalid = true
			return
		}
		args := pos + 1
		nargs := n - 1
		if op >= 19 && op <= 33 && nargs >= 1 {
			id := words[args]
			if id >= 64 || nargs - 1 > 16 {
				m.overflow = true
				return
			}
			m.types[id].used = true
			m.types[id].n = nargs
			m.types[id].words[0] = op
			for i in 1 ..< nargs {
				m.types[id].words[i] = words[args + i]
			}
		}
		if (op == 43 || op == 50) && nargs >= 3 {
			id := words[args + 1]
			if id >= 64 || nargs - 2 > 8 {
				m.overflow = true
				return
			}
			m.consts[id].used = true
			m.consts[id].n = nargs - 2
			for i in 0 ..< nargs - 2 {
				m.consts[id].words[i] = words[args + 2 + i]
			}
		}
		if op == 59 && nargs >= 3 {
			if m.var_n >= len(m.vars) {
				m.overflow = true
				return
			}
			m.vars[m.var_n].used = true
			m.vars[m.var_n].type = words[args]
			m.vars[m.var_n].id = words[args + 1]
			m.vars[m.var_n].storage = words[args + 2]
			m.var_n += 1
		}
		if op == 71 && nargs >= 2 {
			extra := nargs - 2
			if !shader_add_deco(m.decos[:], &m.deco_n, words[args], 0, words[args + 1], words, args + 2, extra) {
				m.overflow = true
				return
			}
		}
		if op == 72 && nargs >= 3 {
			extra := nargs - 3
			if !shader_add_deco(m.members[:], &m.member_n, words[args], words[args + 1], words[args + 2], words, args + 3, extra) {
				m.overflow = true
				return
			}
		}
		if op >= 73 && op <= 75 {
			m.invalid = true
			return
		}
		pos += n
	}
	for v in m.vars {
		if !v.used {
			continue
		}
		if v.storage == 9 {
			m.invalid = true
			return
		}
		key: [64]u8
		key_n := 0
		if v.storage == 0 || v.storage == 2 || v.storage == 12 {
			set: u32 = 0
			binding: u32 = 0
			have_set := false
			have_binding := false
			for d in m.decos {
				if !d.used || d.id != v.id || d.n != 1 {
					continue
				}
				if d.kind == 33 {
					set = d.args[0]
					have_set = true
				}
				if d.kind == 34 {
					binding = d.args[0]
					have_binding = true
				}
			}
			if !have_set || !have_binding {
				m.invalid = true
				return
			}
			text := "descriptor:"
			if !shader_put_text(&key[0], len(key), &key_n, text) || !shader_put_u32(&key[0], len(key), &key_n, binding) || !shader_put(&key[0], len(key), &key_n, ':') || !shader_put_u32(&key[0], len(key), &key_n, set) {
				m.overflow = true
				return
			}
		} else if v.storage == 1 || v.storage == 3 {
			loc: u32 = 0
			have := false
			for d in m.decos {
				if d.used && d.id == v.id && d.kind == 30 && d.n == 1 {
					loc = d.args[0]
					have = true
				}
			}
			if !have {
				continue
			}
			text := "io:"
			if !shader_put_text(&key[0], len(key), &key_n, text) || !shader_put_u32(&key[0], len(key), &key_n, v.storage) || !shader_put(&key[0], len(key), &key_n, ':') || !shader_put_u32(&key[0], len(key), &key_n, loc) {
				m.overflow = true
				return
			}
		} else {
			continue
		}
		if m.sig_n >= len(m.sigs) {
			m.overflow = true
			return
		}
		sig := &m.sigs[m.sig_n]
		for i in 0 ..< key_n {
			sig.key[i] = key[i]
		}
		sig.key_n = key_n
		if !shader_type(m, v.type, 0, &sig.body[0], len(sig.body), &sig.body_n) {
			return
		}
		for prior in 0 ..< m.sig_n {
			if m.sigs[prior].key_n == key_n && shader_eq(m.sigs[prior].key[:key_n], key[:key_n]) {
				m.invalid = true
				return
			}
		}
		m.sig_n += 1
	}
}

shader_put_text :: proc(buf: [^]u8, cap: int, used: ^int, text: string) -> bool {
	raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(text))
	for i in 0 ..< len(text) {
		if !shader_put(buf, cap, used, raw[i]) {
			return false
		}
	}
	return true
}

shader_eq :: proc(a, b: []u8) -> bool {
	if len(a) != len(b) {
		return false
	}
	for i in 0 ..< len(a) {
		if a[i] != b[i] {
			return false
		}
	}
	return true
}

@(export)
cemu_shader_compatible :: proc(left: [^]u32, left_n: c.int, right: [^]u32, right_n: c.int, out, overflow: ^c.int) {
	if overflow != nil {
		overflow^ = 0
	}
	if out != nil {
		out^ = 0
	}
	if out == nil || overflow == nil || left_n < 0 || right_n < 0 || left_n > 4096 || right_n > 4096 {
		if overflow != nil {
			overflow^ = 1
		}
		return
	}
	a: Shader_Mod
	b: Shader_Mod
	shader_build(left, int(left_n), &a)
	shader_build(right, int(right_n), &b)
	if a.overflow || b.overflow {
		overflow^ = 1
		return
	}
	if a.invalid || b.invalid {
		return
	}
	for i in 0 ..< b.sig_n {
		found := false
		for j in 0 ..< a.sig_n {
			if shader_eq(a.sigs[j].key[:a.sigs[j].key_n], b.sigs[i].key[:b.sigs[i].key_n]) && shader_eq(a.sigs[j].body[:a.sigs[j].body_n], b.sigs[i].body[:b.sigs[i].body_n]) {
				found = true
				break
			}
		}
		if !found {
			return
		}
	}
	out^ = 1
}
