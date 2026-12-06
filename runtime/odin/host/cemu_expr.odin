package host

import "core:c"
import "core:c/libc"

Expr :: struct {
	text:  [^]u8,
	n:     int,
	pos:   int,
	depth: int,
	names: [^]cstring,
	vals:  [^]f64,
	nvars: int,
	ok:    bool,
}

expr_fail :: proc(e: ^Expr) {
	e.ok = false
}

expr_finite :: proc(v: f64) -> bool {
	return v == v && v <= 1.7976931348623157e+308 && v >= -1.7976931348623157e+308
}

expr_space :: proc(e: ^Expr) {
	for e.pos < e.n && pixel_space(e.text[e.pos]) {
		e.pos += 1
	}
}

expr_take :: proc(e: ^Expr, ch: u8) -> bool {
	if !e.ok {
		return false
	}
	expr_space(e)
	if e.pos < e.n && e.text[e.pos] == ch {
		e.pos += 1
		return true
	}
	return false
}

expr_alpha :: proc(ch: u8) -> bool {
	return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z')
}

expr_alnum :: proc(ch: u8) -> bool {
	return expr_alpha(ch) || (ch >= '0' && ch <= '9')
}

expr_same :: proc(raw: [^]u8, at, length: int, text: string) -> bool {
	return pixel_same(raw, at, length, text)
}

expr_var :: proc(e: ^Expr, at, length: int) -> f64 {
	if e.names == nil || e.vals == nil {
		expr_fail(e)
		return 0
	}
	for i in 0 ..< e.nvars {
		name := e.names[i]
		if name == nil {
			continue
		}
		raw := ([^]u8)(cast(uintptr)cast(rawptr)name)
		n := 0
		for raw[n] != 0 {
			n += 1
		}
		if n == length {
			same := true
			for j in 0 ..< n {
				if raw[j] != e.text[at + j] {
					same = false
					break
				}
			}
			if same {
				return e.vals[i]
			}
		}
	}
	expr_fail(e)
	return 0
}

expr_number :: proc(e: ^Expr) -> f64 {
	left := e.n - e.pos
	if left < 0 || left > 4096 {
		expr_fail(e)
		return 0
	}
	rest: [4097]u8
	for i in 0 ..< left {
		rest[i] = e.text[e.pos + i]
	}
	rest[left] = 0
	end: [^]u8
	start := cast(cstring)cast(rawptr)&rest[0]
	value := libc.strtod(start, &end)
	start_at := cast(uintptr)cast(rawptr)&rest[0]
	if end == nil || cast(uintptr)end == start_at {
		expr_fail(e)
		return 0
	}
	e.pos += int(cast(uintptr)end - start_at)
	return value
}

expr_atom :: proc(e: ^Expr) -> f64 {
	if !e.ok {
		return 0
	}
	e.depth += 1
	defer e.depth -= 1
	if e.depth > 32 {
		expr_fail(e)
		return 0
	}
	value: f64 = 0
	if expr_take(e, '+') {
		value = expr_atom(e)
	} else if expr_take(e, '-') {
		value = -expr_atom(e)
	} else if expr_take(e, '(') {
		value = expr_sum(e)
		if !expr_take(e, ')') {
			expr_fail(e)
		}
	} else {
		expr_space(e)
		if e.pos >= e.n {
			expr_fail(e)
			return 0
		}
		if e.text[e.pos] == '$' {
			start := e.pos
			e.pos += 1
			for e.pos < e.n && (expr_alnum(e.text[e.pos]) || e.text[e.pos] == '_') {
				e.pos += 1
			}
			value = expr_var(e, start, e.pos - start)
		} else if expr_alpha(e.text[e.pos]) {
			start := e.pos
			e.pos += 1
			for e.pos < e.n && expr_alpha(e.text[e.pos]) {
				e.pos += 1
			}
			name_n := e.pos - start
			if !expr_take(e, '(') {
				expr_fail(e)
				return 0
			}
			a := expr_sum(e)
			if expr_same(e.text, start, name_n, "min") || expr_same(e.text, start, name_n, "max") {
				if !expr_take(e, ',') {
					expr_fail(e)
					return 0
				}
				b := expr_sum(e)
				value = b
				if expr_same(e.text, start, name_n, "min") {
					if a < b {
						value = a
					}
				} else if a > b {
					value = a
				}
			} else if expr_same(e.text, start, name_n, "floor") {
				value = libc.floor(a)
			} else if expr_same(e.text, start, name_n, "ceil") {
				value = libc.ceil(a)
			} else if expr_same(e.text, start, name_n, "round") {
				value = libc.round(a)
			} else {
				expr_fail(e)
				return 0
			}
			if !expr_take(e, ')') {
				expr_fail(e)
			}
		} else {
			value = expr_number(e)
		}
	}
	if !expr_finite(value) {
		expr_fail(e)
	}
	return value
}

expr_product :: proc(e: ^Expr) -> f64 {
	a := expr_atom(e)
	for e.ok {
		if expr_take(e, '*') {
			a *= expr_atom(e)
		} else if expr_take(e, '/') {
			b := expr_atom(e)
			if b == 0 {
				expr_fail(e)
				return 0
			}
			a /= b
		} else if expr_take(e, '%') {
			b := expr_atom(e)
			if b == 0 {
				expr_fail(e)
				return 0
			}
			a = libc.fmod(a, b)
		} else {
			break
		}
		if !expr_finite(a) {
			expr_fail(e)
		}
	}
	return a
}

expr_sum :: proc(e: ^Expr) -> f64 {
	a := expr_product(e)
	for e.ok {
		if expr_take(e, '+') {
			a += expr_product(e)
		} else if expr_take(e, '-') {
			a -= expr_product(e)
		} else {
			break
		}
		if !expr_finite(a) {
			expr_fail(e)
		}
	}
	return a
}

@(export)
cemu_expression :: proc(text: cstring, text_n: c.int, names: [^]cstring, vals: [^]f64, nvars: c.int, out: ^f64, ok: ^c.int) {
	if ok != nil {
		ok^ = 0
	}
	if out == nil || ok == nil || text_n < 0 || text_n > 4096 {
		return
	}
	if text_n > 0 && text == nil {
		return
	}
	raw: [^]u8 = nil
	if text != nil {
		raw = ([^]u8)(cast(uintptr)cast(rawptr)text)
	}
	e := Expr {
		text = raw,
		n = int(text_n),
		names = names,
		vals = vals,
		nvars = int(nvars),
		ok = true,
	}
	value := expr_sum(&e)
	expr_space(&e)
	if !e.ok || e.pos != e.n || !expr_finite(value) {
		return
	}
	out^ = value
	ok^ = 1
}

cemu_slot :: proc(base: [^]u8, stride, index: int) -> [^]u8 {
	return ([^]u8)(uintptr(base) + uintptr(index * stride))
}

cemu_eq :: proc(a, b: [^]u8) -> bool {
	i := 0
	for {
		if a[i] != b[i] {
			return false
		}
		if a[i] == 0 {
			return true
		}
		i += 1
	}
}

cemu_copy :: proc(dst, src: [^]u8, cap: int) -> bool {
	n := 0
	for src[n] != 0 {
		if n + 1 >= cap {
			return false
		}
		dst[n] = src[n]
		n += 1
	}
	dst[n] = 0
	return true
}

@(export)
cemu_options :: proc(cats, pcats, pnames: [^]u8, cat_n, preset_n, stride: c.int, out_n: ^c.int, out_names, out_defaults: [^]u8, out_choice_n: [^]c.int, out_choices: [^]u8, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if out_n != nil {
		out_n^ = 0
	}
	if fail == nil || out_n == nil || out_names == nil || out_defaults == nil || out_choice_n == nil || out_choices == nil || stride < 2 {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	if cat_n < 0 || preset_n < 0 || cat_n > 16 || preset_n > 64 || (cat_n > 0 && cats == nil) || (preset_n > 0 && (pcats == nil || pnames == nil)) {
		fail^ = 1
		return
	}
	for i in 0 ..< int(cat_n) {
		cat := cemu_slot(cats, int(stride), i)
		choice_n := 0
		first: [^]u8 = nil
		for p in 0 ..< int(preset_n) {
			if !cemu_eq(cemu_slot(pcats, int(stride), p), cat) {
				continue
			}
			if choice_n >= 32 {
				fail^ = 1
				return
			}
			name := cemu_slot(pnames, int(stride), p)
			if first == nil {
				first = name
			}
			dst := cemu_slot(out_choices, int(stride), i * 32 + choice_n)
			if !cemu_copy(dst, name, int(stride)) {
				fail^ = 1
				return
			}
			choice_n += 1
		}
		if choice_n == 0 || first == nil {
			fail^ = 1
			return
		}
		if !cemu_copy(cemu_slot(out_names, int(stride), i), cat, int(stride)) || !cemu_copy(cemu_slot(out_defaults, int(stride), i), first, int(stride)) {
			fail^ = 1
			return
		}
		out_choice_n[i] = c.int(choice_n)
	}
	out_n^ = cat_n
}

@(export)
cemu_extent :: proc(present, vulkan: c.int, width, height, format, depth, tile: u32, n: c.int, shaders: [^]c.int, rw, rh, rd, row, roh: [^]u32, format_n: [^]c.int, formats: [^]u32, tile_n: [^]c.int, tiles: [^]u32, hit: ^c.int, ow, oh: ^u32, index, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if hit != nil {
		hit^ = 0
	}
	if index != nil {
		index^ = -1
	}
	if fail == nil || hit == nil || ow == nil || oh == nil || index == nil || n < 0 || n > 64 {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	if n > 0 && (shaders == nil || rw == nil || rh == nil || rd == nil || row == nil || roh == nil || format_n == nil || formats == nil || tile_n == nil || tiles == nil) {
		fail^ = 1
		return
	}
	if present == 0 {
		return
	}
	for i in 0 ..< int(n) {
		if shaders[i] != 0 && vulkan == 0 {
			continue
		}
		if rw[i] != 0 && rw[i] != width {
			continue
		}
		if rh[i] != 0 && rh[i] != height {
			continue
		}
		if rd[i] != 0 && rd[i] != depth {
			continue
		}
		if format_n[i] < 0 || format_n[i] > 64 || tile_n[i] < 0 || tile_n[i] > 64 {
			fail^ = 1
			return
		}
		if format_n[i] > 0 {
			ok := false
			for f in 0 ..< int(format_n[i]) {
				if formats[i * 64 + f] == format {
					ok = true
				}
			}
			if !ok {
				continue
			}
		}
		if tile_n[i] > 0 {
			ok := false
			for t in 0 ..< int(tile_n[i]) {
				if tiles[i * 64 + t] == tile {
					ok = true
				}
			}
			if !ok {
				continue
			}
		}
		use_w := row[i] == 0
		use_h := roh[i] == 0
		ow^ = width if use_w else row[i]
		oh^ = height if use_h else roh[i]
		hit^ = 1
		index^ = c.int(i)
		return
	}
}

@(export)
cemu_shader_text :: proc(enabled: c.int, base, aux: u64, vertex, n: c.int, bases, auxs: [^]u64, verts, offs, lens: [^]c.int, blob: [^]u8, blob_n: c.int, out_n: ^c.int, out: [^]u8, out_cap: c.int, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if out_n != nil {
		out_n^ = 0
	}
	if fail == nil || out_n == nil || out == nil || out_cap < 0 || n < 0 || n > 32 || blob_n < 0 {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	if n > 0 && (bases == nil || auxs == nil || verts == nil || offs == nil || lens == nil || blob == nil) {
		fail^ = 1
		return
	}
	if enabled == 0 {
		return
	}
	for i in 0 ..< int(n) {
		if bases[i] != base || auxs[i] != aux || verts[i] != vertex {
			continue
		}
		off := int(offs[i])
		len := int(lens[i])
		if off < 0 || len < 0 || off + len > int(blob_n) || len > int(out_cap) {
			fail^ = 1
			return
		}
		for b in 0 ..< len {
			out[b] = blob[off + b]
		}
		out_n^ = c.int(len)
		return
	}
}

cemu_push :: proc(out: [^]u8, n: ^int, cap: int, src: [^]u8, count: int) -> bool {
	if count < 0 || n^ > cap - count {
		return false
	}
	for i in 0 ..< count {
		out[n^ + i] = src[i]
	}
	n^ += count
	return true
}

cemu_name_eq :: proc(text: [^]u8, at, n: int, name: cstring) -> bool {
	if name == nil {
		return false
	}
	raw := ([^]u8)(cast(uintptr)cast(rawptr)name)
	i := 0
	for at + i < n && raw[i] != 0 {
		if text[at + i] != raw[i] {
			return false
		}
		i += 1
	}
	return at + i == n && raw[i] == 0
}

@(export)
cemu_expand :: proc(src: [^]u8, src_n: c.int, names, values: [^]cstring, nvars: c.int, out: [^]u8, out_cap: c.int, out_n, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if out_n != nil {
		out_n^ = 0
	}
	if fail == nil || out_n == nil || out == nil || src_n < 0 || out_cap < 1 || nvars < 0 || nvars > 32 || (src_n > 0 && src == nil) || (nvars > 0 && (names == nil || values == nil)) {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	n := 0
	line := false
	block := false
	i := 0
	for i < int(src_n) {
		if line {
			end := i
			for end < int(src_n) && src[end] != '\n' {
				end += 1
			}
			count := end - i
			if end < int(src_n) {
				count += 1
			}
			if !cemu_push(out, &n, int(out_cap), cemu_slot(src, 1, i), count) {
				fail^ = 1
				return
			}
			if end >= int(src_n) {
				i = int(src_n)
				break
			}
			i = end + 1
			line = false
			continue
		}
		if block {
			end := i
			found := false
			for end + 1 < int(src_n) {
				if src[end] == '*' && src[end + 1] == '/' {
					found = true
					break
				}
				end += 1
			}
			if !found {
				fail^ = 1
				return
			}
			if !cemu_push(out, &n, int(out_cap), cemu_slot(src, 1, i), end + 2 - i) {
				fail^ = 1
				return
			}
			i = end + 2
			block = false
			continue
		}
		if i + 1 < int(src_n) && src[i] == '/' && src[i + 1] == '/' {
			line = true
			continue
		}
		if i + 1 < int(src_n) && src[i] == '/' && src[i + 1] == '*' {
			if !cemu_push(out, &n, int(out_cap), cemu_slot(src, 1, i), 2) {
				fail^ = 1
				return
			}
			i += 2
			block = true
			continue
		}
		if src[i] != '$' {
			if !cemu_push(out, &n, int(out_cap), cemu_slot(src, 1, i), 1) {
				fail^ = 1
				return
			}
			i += 1
			continue
		}
		start := i
		i += 1
		for i < int(src_n) {
			c := src[i]
			digit := c >= '0' && c <= '9'
			upper := c >= 'A' && c <= 'Z'
			lower := c >= 'a' && c <= 'z'
			if !(digit || upper || lower || c == '_') {
				break
			}
			i += 1
		}
		value: cstring = nil
		for v in 0 ..< int(nvars) {
			if cemu_name_eq(src, start, i, names[v]) {
				value = values[v]
				break
			}
		}
		if value == nil {
			fail^ = 1
			return
		}
		raw := ([^]u8)(cast(uintptr)cast(rawptr)value)
		paren := [2]u8{'(', ')'}
		if !cemu_push(out, &n, int(out_cap), raw_data(paren[:1]), 1) {
			fail^ = 1
			return
		}
		vn := 0
		for raw[vn] != 0 {
			vn += 1
		}
		if !cemu_push(out, &n, int(out_cap), raw, vn) || !cemu_push(out, &n, int(out_cap), raw_data(paren[1:2]), 1) {
			fail^ = 1
			return
		}
	}
	version := -1
	mark := [8]u8{'#', 'v', 'e', 'r', 's', 'i', 'o', 'n'}
	if n >= 8 {
		for p in 0 ..= n - 8 {
			same := true
			for k in 0 ..< 8 {
				if out[p + k] != mark[k] {
					same = false
				}
			}
			if same {
				version = p
				break
			}
		}
	}
	if version < 0 {
		fail^ = 1
		return
	}
	end := version
	for end < n && out[end] != '\n' {
		end += 1
	}
	if end >= n {
		fail^ = 1
		return
	}
	header := "#version 450\n#ifndef VULKAN\n#define VULKAN 1\n#endif"
	header_n := len(header)
	span := end - version
	next := n - span + header_n
	if next > int(out_cap) || next < 0 {
		fail^ = 1
		return
	}
	if header_n != span {
		if header_n > span {
			shift := header_n - span
			p := n - 1
			for p >= end {
				out[p + shift] = out[p]
				p -= 1
			}
		} else {
			drop := span - header_n
			for p in end ..< n {
				out[p - drop] = out[p]
			}
		}
	}
	raw_header := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(header))
	for k in 0 ..< header_n {
		out[version + k] = raw_header[k]
	}
	out_n^ = c.int(next)
}
