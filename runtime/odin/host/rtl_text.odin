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

hebrew_letter :: proc(cp: c.uint32_t) -> bool {
	return (cp >= 0x05D0 && cp <= 0x05EA) || (cp >= 0x05EF && cp <= 0x05F2)
}

@(export)
rtl_bidi_class :: proc(cp: c.uint32_t, out: ^c.uint8_t) {
	if out == nil {
		return
	}
	if cp == 0x0A || cp == 0x0D || cp == 0x1C || cp == 0x1D || cp == 0x1E || cp == 0x85 || cp == 0x2029 {
		out^ = 10
		return
	}
	if cp == 0x09 || cp == 0x0B || cp == 0x1F {
		out^ = 11
		return
	}
	if cp == 0x0C || cp == 0x20 || cp == 0x3000 || cp == 0x2028 || (cp >= 0x2000 && cp <= 0x200A) {
		out^ = 12
		return
	}
	if cp < 0x20 || cp == 0x7F || (cp >= 0x80 && cp < 0xA0) || cp == 0x200B || cp == 0x200C || cp == 0x200D || cp == 0xFEFF {
		out^ = 9
		return
	}
	if cp >= '0' && cp <= '9' {
		out^ = 3
		return
	}
	if (cp >= 0xFF10 && cp <= 0xFF19) || (cp >= 0x06F0 && cp <= 0x06F9) || cp == 0xB2 || cp == 0xB3 || cp == 0xB9 {
		out^ = 3
		return
	}
	if (cp >= 0x0660 && cp <= 0x0669) || cp == 0x066B || cp == 0x066C {
		out^ = 6
		return
	}
	if cp == '+' || cp == '-' || cp == 0xFF0B || cp == 0xFF0D {
		out^ = 4
		return
	}
	if cp == '#' || cp == '$' || cp == '%' || cp == 0xA2 || cp == 0xA3 || cp == 0xA4 || cp == 0xA5 || cp == 0xB0 || cp == 0xB1 || cp == 0x066A || cp == 0x20AC || cp == 0x2030 || cp == 0xFF03 || cp == 0xFF04 || cp == 0xFF05 {
		out^ = 5
		return
	}
	if cp == ',' || cp == '.' || cp == '/' || cp == ':' || cp == 0xA0 || cp == 0x060C || cp == 0xFF0C || cp == 0xFF0E || cp == 0xFF0F || cp == 0xFF1A {
		out^ = 7
		return
	}
	if rtl_mark(cp) {
		out^ = 8
		return
	}
	if hebrew_letter(cp) || (cp >= 0xFB1D && cp <= 0xFB4F) || (cp >= 0x0590 && cp <= 0x05FF) {
		out^ = 1
		return
	}
	if (cp >= 0x0600 && cp <= 0x07BF) || (cp >= 0xFB50 && cp <= 0xFDFF) || (cp >= 0xFE70 && cp <= 0xFEFE) {
		out^ = 2
		return
	}
	if cp < 0x80 && !((cp >= 'A' && cp <= 'Z') || (cp >= 'a' && cp <= 'z')) {
		out^ = 13
		return
	}
	if (cp >= 0xA1 && cp <= 0xBF) || cp == 0xD7 || cp == 0xF7 {
		out^ = 13
		return
	}
	if (cp >= 0x2010 && cp <= 0x2027) || (cp >= 0x2030 && cp <= 0x2BFF) || (cp >= 0x3001 && cp <= 0x3003) || (cp >= 0x3008 && cp <= 0x3011) || (cp >= 0xE000 && cp <= 0xF8FF) || (cp >= 0xFE50 && cp <= 0xFE6B) || (cp >= 0xFF01 && cp <= 0xFF0F) || (cp >= 0xFF1A && cp <= 0xFF20) || (cp >= 0xFF3B && cp <= 0xFF40) || (cp >= 0xFF5B && cp <= 0xFF65) || cp == 0xFFFD {
		out^ = 13
		return
	}
	out^ = 0
}

@(export)
rtl_visual_order :: proc(levels_in: [^]u8, n: c.size_t, ws: [^]u8, ws_n: c.size_t, para: c.int, out: [^]c.size_t) {
	if out == nil || n == 0 || n > 4096 {
		return
	}
	levels: [4096]u8
	order: [4096]c.size_t
	for i in 0 ..< int(n) {
		levels[i] = levels_in[i]
		order[i] = c.size_t(i)
	}
	i := int(n)
	for i > 0 && c.size_t(i - 1) < ws_n && ws != nil && ws[i - 1] != 0 {
		i -= 1
		levels[i] = u8(para)
	}
	hi: u8 = 0
	lo_odd: u8 = 255
	for k in 0 ..< int(n) {
		if levels[k] > hi {
			hi = levels[k]
		}
		if levels[k] & 1 != 0 && levels[k] < lo_odd {
			lo_odd = levels[k]
		}
	}
	for level := int(hi); level >= int(lo_odd) && level > 0; level -= 1 {
		at := 0
		for at < int(n) {
			if int(levels[order[at]]) < level {
				at += 1
				continue
			}
			end := at
			for end < int(n) && int(levels[order[end]]) >= level {
				end += 1
			}
			a := at
			b := end
			for a + 1 < b {
				b -= 1
				tmp := order[a]
				order[a] = order[b]
				order[b] = tmp
				a += 1
			}
			at = end
		}
	}
	for k in 0 ..< int(n) {
		out[k] = order[k]
	}
}

@(export)
rtl_resolve_levels :: proc(cls: [^]u8, n: c.size_t, para: c.int, out: [^]u8) {
	if out == nil || n == 0 || n > 4096 {
		return
	}
	t: [4096]u8
	idx: [4096]int
	for i in 0 ..< int(n) {
		t[i] = cls[i]
		out[i] = u8(para)
	}
	sos: u8 = 0
	if (para & 1) != 0 {
		sos = 1
	}
	m := 0
	for i in 0 ..< int(n) {
		if t[i] != 9 {
			idx[m] = i
			m += 1
		}
	}
	for k in 0 ..< m {
		if t[idx[k]] == 8 {
			if k > 0 {
				t[idx[k]] = t[idx[k - 1]]
			} else {
				t[idx[k]] = sos
			}
		}
	}
	strong := sos
	for k in 0 ..< m {
		b := t[idx[k]]
		if b == 0 || b == 1 || b == 2 {
			strong = b
		} else if b == 3 && strong == 2 {
			t[idx[k]] = 6
		}
	}
	for k in 0 ..< m {
		if t[idx[k]] == 2 {
			t[idx[k]] = 1
		}
	}
	for k := 1; k + 1 < m; k += 1 {
		b := t[idx[k]]
		prev := t[idx[k - 1]]
		next := t[idx[k + 1]]
		if b == 4 && prev == 3 && next == 3 {
			t[idx[k]] = 3
		} else if b == 7 && prev == 3 && next == 3 {
			t[idx[k]] = 3
		} else if b == 7 && prev == 6 && next == 6 {
			t[idx[k]] = 6
		}
	}
	k := 0
	for k < m {
		if t[idx[k]] != 5 {
			k += 1
			continue
		}
		e := k
		for e < m && t[idx[e]] == 5 {
			e += 1
		}
		en := (k > 0 && t[idx[k - 1]] == 3) || (e < m && t[idx[e]] == 3)
		if en {
			for q := k; q < e; q += 1 {
				t[idx[q]] = 3
			}
		}
		k = e
	}
	for i in 0 ..< m {
		b := t[idx[i]]
		if b == 4 || b == 5 || b == 7 {
			t[idx[i]] = 13
		}
	}
	strong = sos
	for i in 0 ..< m {
		b := t[idx[i]]
		if b == 0 || b == 1 {
			strong = b
		} else if b == 3 && strong == 0 {
			t[idx[i]] = 0
		}
	}
	k = 0
	for k < m {
		b := t[idx[k]]
		neutral := b == 12 || b == 13 || b == 11 || b == 10
		if !neutral {
			k += 1
			continue
		}
		e := k
		for e < m {
			nb := t[idx[e]]
			if !(nb == 12 || nb == 13 || nb == 11 || nb == 10) {
				break
			}
			e += 1
		}
		before := sos
		if k > 0 {
			if t[idx[k - 1]] == 0 {
				before = 0
			} else {
				before = 1
			}
		}
		after := sos
		if e < m {
			if t[idx[e]] == 0 {
				after = 0
			} else {
				after = 1
			}
		}
		d := sos
		if before == after {
			d = before
		}
		for q := k; q < e; q += 1 {
			t[idx[q]] = d
		}
		k = e
	}
	for i in 0 ..< m {
		b := t[idx[i]]
		l := u8(para)
		if (para & 1) != 0 {
			if b == 0 || b == 3 || b == 6 {
				l = u8(para + 1)
			}
		} else if b == 1 {
			l = u8(para + 1)
		} else if b == 6 || b == 3 {
			l = u8(para + 2)
		}
		out[idx[i]] = l
	}
	for i in 0 ..< int(n) {
		if cls[i] == 9 {
			if i > 0 {
				out[i] = out[i - 1]
			} else {
				out[i] = u8(para)
			}
		}
	}
}

@(export)
rtl_reorder_line :: proc(pen: [^]f32, advance: [^]f32, level: [^]u8, ws: [^]u8, n: c.size_t, para: c.int, out: [^]f32) {
	if out == nil || n == 0 || n > 4096 {
		return
	}
	levels: [4096]u8
	flags: [4096]u8
	order: [4096]c.size_t
	for i in 0 ..< int(n) {
		levels[i] = level[i]
		flags[i] = 0
		if ws != nil && ws[i] != 0 {
			flags[i] = 1
		}
	}
	rtl_visual_order(&levels[0], n, &flags[0], n, para, &order[0])
	x := pen[0]
	for k in 0 ..< int(n) {
		i := int(order[k])
		out[i] = x
		x += advance[i]
		if k + 1 < int(n) {
			j := int(order[k + 1])
			gap_i: f32 = 0
			if i + 1 < int(n) {
				gap_i = pen[i + 1] - (pen[i] + advance[i])
			}
			gap_j: f32 = 0
			if j + 1 < int(n) {
				gap_j = pen[j + 1] - (pen[j] + advance[j])
			}
			if j == i + 1 {
				x += gap_i
			} else if j + 1 == i {
				x += gap_j
			} else {
				x += gap_i
			}
		}
	}
}

shape_has_fn :: proc "c" (cp: c.uint32_t, user: rawptr) -> c.int

join_of :: proc(cp: c.uint32_t) -> u8 {
	v: c.uint8_t = 0
	rtl_joining_type(cp, &v)
	return v
}

form_of :: proc(cp: c.uint32_t, form: c.uint8_t) -> c.uint32_t {
	v: c.uint32_t = 0
	rtl_presentation_form(cp, form, &v)
	return v
}

lam_of :: proc(alef: c.uint32_t, final_form: c.bool) -> c.uint32_t {
	v: c.uint32_t = 0
	rtl_lam_alef(alef, final_form, &v)
	return v
}

glyph_has :: proc(has: shape_has_fn, user: rawptr, cp: c.uint32_t) -> bool {
	if has == nil {
		return false
	}
	return has(cp, user) != 0
}

joins_left :: proc(j: u8) -> bool {
	return j == 2 || j == 4
}

joins_right :: proc(j: u8) -> bool {
	return j == 2 || j == 1 || j == 4
}

neighbour_cp :: proc(text: [^]c.uint16_t, n: int, i: int, step: int) -> c.uint32_t {
	k := i
	for {
		if step < 0 {
			if k == 0 {
				return 0
			}
			k -= 1
		} else {
			if k + 1 >= n {
				return 0
			}
			k += 1
		}
		c := c.uint32_t(text[k])
		if join_of(c) != 3 {
			return c
		}
	}
}

shape_one :: proc(text: [^]c.uint16_t, nn: int, i: int, has: shape_has_fn, user: rawptr, code_out: ^c.uint32_t, skip_out: ^bool) {
	cp := c.uint32_t(text[i])
	code := cp
	skip := false
	if rtl_mark(cp) {
		skip = !glyph_has(has, user, cp)
	} else {
		j := join_of(cp)
		if j != 0 && j != 3 {
			prev := neighbour_cp(text, nn, i, -1)
			next := neighbour_cp(text, nn, i, 1)
			join_prev := joins_right(j) && joins_left(join_of(prev))
			handled := false
			if cp == 0x0644 && lam_of(next, false) != 0 && glyph_has(has, user, lam_of(next, join_prev == true)) {
				code = lam_of(next, join_prev == true)
				handled = true
			} else if lam_of(cp, false) != 0 && prev == 0x0644 {
				k := i
				for k > 0 && c.uint32_t(text[k - 1]) != 0x0644 {
					k -= 1
				}
				before: c.uint32_t = 0
				if k > 0 {
					before = neighbour_cp(text, nn, k - 1, -1)
				}
				if glyph_has(has, user, lam_of(cp, joins_left(join_of(before)) == true)) {
					skip = true
					handled = true
				}
			}
			if !handled {
				join_next := joins_left(j) && joins_right(join_of(next))
				form: c.uint8_t = 0
				if join_prev && join_next {
					form = 3
				} else if join_prev {
					form = 1
				} else if join_next {
					form = 2
				}
				for pass in 0 ..< 3 {
					f := form
					if pass > 0 {
						if form == 3 && pass == 1 {
							f = 1
						} else {
							f = 0
						}
					}
					p := form_of(cp, f)
					if p != 0 && glyph_has(has, user, p) {
						code = p
						break
					}
				}
			}
		}
	}
	code_out^ = code
	skip_out^ = skip
}

@(export)
rtl_shape :: proc(text: [^]c.uint16_t, n: c.size_t, has: shape_has_fn, user: rawptr, out: [^]c.uint32_t, out_n: ^c.size_t) {
	if out_n == nil || n == 0 || n > 4096 || text == nil || out == nil {
		if out_n != nil && n == 0 {
			out_n^ = 0
		}
		return
	}
	count := 0
	nn := int(n)
	for i in 0 ..< nn {
		code: c.uint32_t
		skip: bool
		shape_one(text, nn, i, has, user, &code, &skip)
		if !skip {
			out[count] = code
			count += 1
		}
	}
	out_n^ = c.size_t(count)
}

mirror_of :: proc(cp: c.uint32_t) -> c.uint32_t {
	if cp == '(' { return ')' }
	if cp == ')' { return '(' }
	if cp == '<' { return '>' }
	if cp == '>' { return '<' }
	if cp == '[' { return ']' }
	if cp == ']' { return '[' }
	if cp == '{' { return '}' }
	if cp == '}' { return '{' }
	if cp == 0xAB { return 0xBB }
	if cp == 0xBB { return 0xAB }
	if cp == 0x2039 { return 0x203A }
	if cp == 0x203A { return 0x2039 }
	if cp == 0x3008 { return 0x3009 }
	if cp == 0x3009 { return 0x3008 }
	if cp == 0x300A { return 0x300B }
	if cp == 0x300B { return 0x300A }
	if cp == 0x300C { return 0x300D }
	if cp == 0x300D { return 0x300C }
	if cp == 0x300E { return 0x300F }
	if cp == 0x300F { return 0x300E }
	if cp == 0x3010 { return 0x3011 }
	if cp == 0x3011 { return 0x3010 }
	if cp == 0xFF08 { return 0xFF09 }
	if cp == 0xFF09 { return 0xFF08 }
	if cp == 0xFF3B { return 0xFF3D }
	if cp == 0xFF3D { return 0xFF3B }
	if cp == 0xE0A0 { return 0xE0A1 }
	if cp == 0xE0A1 { return 0xE0A0 }
	return cp
}

@(export)
rtl_mirror :: proc(cp: c.uint32_t, out: ^c.uint32_t) {
	if out == nil {
		return
	}
	out^ = mirror_of(cp)
}

@(export)
rtl_plan :: proc(text: [^]c.uint16_t, n: c.size_t, has: shape_has_fn, user: rawptr, rtl_out: ^c.int, code: [^]c.uint32_t, skip: [^]u8, level: [^]u8, ws: [^]u8) {
	if n == 0 || n > 4096 || text == nil {
		if rtl_out != nil {
			rtl_out^ = 0
		}
		return
	}
	cls: [4096]u8
	is_char: [4096]u8
	units: [4096]c.uint16_t
	for i in 0 ..< int(n) {
		cls[i] = 9
		is_char[i] = 0
		code[i] = c.uint32_t(text[i])
		skip[i] = 0
		level[i] = 0
		ws[i] = 0
		units[i] = text[i]
	}
	rtl: c.int = 0
	i := 0
	for i < int(n) {
		unit := text[i]
		if unit == 0x0E && i + 3 < int(n) {
			length := 4 + int(text[i + 3]) / 2
			if text[i + 1] == 3 {
				cls[i] = 13
			}
			i += length
			continue
		}
		if unit == 0x0F && i + 2 < int(n) {
			i += 3
			continue
		}
		class: c.uint8_t = 0
		rtl_bidi_class(c.uint32_t(unit), &class)
		cls[i] = class
		is_char[i] = 1
		if class == 1 || class == 2 {
			rtl = 1
		}
		i += 1
	}
	if rtl_out != nil {
		rtl_out^ = rtl
	}
	if rtl == 0 {
		return
	}
	for k in 0 ..< int(n) {
		if is_char[k] == 0 {
			units[k] = 0x0B
		}
	}
	for k in 0 ..< int(n) {
		if is_char[k] == 0 {
			continue
		}
		shaped: c.uint32_t
		omit: bool
		shape_one(&units[0], int(n), k, has, user, &shaped, &omit)
		code[k] = shaped
		if omit {
			skip[k] = 1
		}
		if cls[k] == 12 || cls[k] == 11 {
			ws[k] = 1
		}
	}
	a := 0
	for a < int(n) {
		b := a
		for b < int(n) && !(is_char[b] != 0 && cls[b] == 10) {
			b += 1
		}
		para: [4096]u8
		lv: [4096]u8
		span := b - a
		for k in 0 ..< span {
			para[k] = cls[a + k]
		}
		if span > 0 {
			rtl_resolve_levels(&para[0], c.size_t(span), 1, &lv[0])
			for k in 0 ..< span {
				level[a + k] = lv[k]
			}
		}
		if b < int(n) {
			level[b] = 1
		}
		a = b + 1
	}
	for k in 0 ..< int(n) {
		if is_char[k] != 0 && (level[k] & 1) != 0 {
			m := mirror_of(c.uint32_t(text[k]))
			if m != c.uint32_t(text[k]) {
				code[k] = m
			}
		}
	}
}
