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
