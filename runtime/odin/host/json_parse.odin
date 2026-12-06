package host

import "core:c"
import "core:c/libc"

Json :: struct {
	s:   [^]u8,
	n:   int,
	p:   int,
	frag: [^]u8,
	cap: int,
	at:  int,
	err: [160]u8,
	err_n: int,
	bad: bool,
	over: bool,
}

json_ws :: proc(j: ^Json) {
	for j.p < j.n {
		c := j.s[j.p]
		if c != ' ' && c != '\n' && c != '\r' && c != '\t' {
			return
		}
		j.p += 1
	}
}

json_fail :: proc(j: ^Json, msg: string) {
	if j.bad || j.over {
		return
	}
	j.bad = true
	raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(msg))
	n := 0
	for i in 0 ..< len(msg) {
		if n + 1 >= len(j.err) {
			j.over = true
			return
		}
		j.err[n] = raw[i]
		n += 1
	}
	tail := " at byte "
	traw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(tail))
	for i in 0 ..< len(tail) {
		if n + 1 >= len(j.err) {
			j.over = true
			return
		}
		j.err[n] = traw[i]
		n += 1
	}
	v := j.p
	digs: [16]u8
	nd := 0
	if v == 0 {
		digs[0] = '0'
		nd = 1
	} else {
		for v > 0 {
			digs[nd] = u8('0' + v % 10)
			nd += 1
			v /= 10
		}
	}
	for i := nd - 1; i >= 0; i -= 1 {
		if n + 1 >= len(j.err) {
			j.over = true
			return
		}
		j.err[n] = digs[i]
		n += 1
	}
	j.err_n = n
}

json_take :: proc(j: ^Json, ch: u8) -> bool {
	json_ws(j)
	if j.p < j.n && j.s[j.p] == ch {
		j.p += 1
		return true
	}
	return false
}

json_put :: proc(j: ^Json, dst: [^]u8, at, cap: int, c: u8) -> int {
	if at < 0 || at + 1 > cap {
		j.over = true
		return -1
	}
	dst[at] = c
	return at + 1
}

json_quote :: proc(j: ^Json, dst: [^]u8, at0, cap: int, src: [^]u8, n: int) -> int {
	at := at0
	hex := "0123456789abcdef"
	hraw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(hex))
	at = json_put(j, dst, at, cap, '"')
	for i in 0 ..< n {
		if at < 0 {
			return -1
		}
		c := src[i]
		if c == '"' || c == '\\' {
			at = json_put(j, dst, at, cap, '\\')
			at = json_put(j, dst, at, cap, c)
		} else if c < 32 {
			at = json_put(j, dst, at, cap, '\\')
			at = json_put(j, dst, at, cap, 'u')
			at = json_put(j, dst, at, cap, '0')
			at = json_put(j, dst, at, cap, '0')
			at = json_put(j, dst, at, cap, hraw[c >> 4])
			at = json_put(j, dst, at, cap, hraw[c & 15])
		} else {
			at = json_put(j, dst, at, cap, c)
		}
	}
	return json_put(j, dst, at, cap, '"')
}

json_utf8 :: proc(j: ^Json, dst: [^]u8, at0, cap: int, cp: int) -> int {
	at := at0
	if cp < 128 {
		return json_put(j, dst, at, cap, u8(cp))
	}
	if cp < 2048 {
		at = json_put(j, dst, at, cap, u8(192 | (cp >> 6)))
		return json_put(j, dst, at, cap, u8(128 | (cp & 63)))
	}
	if cp < 65536 {
		at = json_put(j, dst, at, cap, u8(224 | (cp >> 12)))
		at = json_put(j, dst, at, cap, u8(128 | ((cp >> 6) & 63)))
		return json_put(j, dst, at, cap, u8(128 | (cp & 63)))
	}
	at = json_put(j, dst, at, cap, u8(240 | (cp >> 18)))
	at = json_put(j, dst, at, cap, u8(128 | ((cp >> 12) & 63)))
	at = json_put(j, dst, at, cap, u8(128 | ((cp >> 6) & 63)))
	return json_put(j, dst, at, cap, u8(128 | (cp & 63)))
}

json_hex4 :: proc(j: ^Json) -> int {
	n := 0
	for _ in 0 ..< 4 {
		if j.p >= j.n {
			json_fail(j, "Short Unicode escape")
			return 0
		}
		c := j.s[j.p]
		j.p += 1
		d := -1
		if c >= '0' && c <= '9' {
			d = int(c - '0')
		} else if c >= 'a' && c <= 'f' {
			d = int(c - 'a' + 10)
		} else if c >= 'A' && c <= 'F' {
			d = int(c - 'A' + 10)
		}
		if d < 0 {
			json_fail(j, "Invalid Unicode escape")
			return 0
		}
		n = n * 16 + d
	}
	return n
}

json_str :: proc(j: ^Json, dst: [^]u8, at0, cap: int) -> (int, int) {
	at := at0
	start := at
	if !json_take(j, '"') {
		json_fail(j, "Expected string")
		return at, 0
	}
	for j.p < j.n && !j.bad {
		c := j.s[j.p]
		j.p += 1
		if c == '"' {
			return start, at - start
		}
		if c < 32 {
			json_fail(j, "Control byte in string")
			return at, 0
		}
		if c != '\\' {
			at = json_put(j, dst, at, cap, c)
			continue
		}
		if j.p >= j.n {
			json_fail(j, "Short escape")
			return at, 0
		}
		e := j.s[j.p]
		j.p += 1
		switch e {
		case '"', '\\', '/':
			at = json_put(j, dst, at, cap, e)
		case 'b':
			at = json_put(j, dst, at, cap, '\b')
		case 'f':
			at = json_put(j, dst, at, cap, '\f')
		case 'n':
			at = json_put(j, dst, at, cap, '\n')
		case 'r':
			at = json_put(j, dst, at, cap, '\r')
		case 't':
			at = json_put(j, dst, at, cap, '\t')
		case 'u':
			cp := json_hex4(j)
			if j.bad {
				return at, 0
			}
			if cp >= 0xd800 && cp <= 0xdbff {
				if j.p + 2 > j.n || j.s[j.p] != '\\' || j.s[j.p + 1] != 'u' {
					json_fail(j, "Missing surrogate")
					return at, 0
				}
				j.p += 2
				low := json_hex4(j)
				if j.bad {
					return at, 0
				}
				if low < 0xdc00 || low > 0xdfff {
					json_fail(j, "Invalid surrogate")
					return at, 0
				}
				cp = 0x10000 + ((cp - 0xd800) << 10) + low - 0xdc00
			} else if cp >= 0xdc00 && cp <= 0xdfff {
				json_fail(j, "Unexpected surrogate")
				return at, 0
			}
			at = json_utf8(j, dst, at, cap, cp)
		case:
			json_fail(j, "Invalid escape")
			return at, 0
		}
		if at < 0 {
			return -1, 0
		}
	}
	json_fail(j, "Unterminated string")
	return at, 0
}

json_lit :: proc(j: ^Json, word: string) -> bool {
	raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(word))
	if j.p + len(word) > j.n {
		return false
	}
	for i in 0 ..< len(word) {
		if j.s[j.p + i] != raw[i] {
			return false
		}
	}
	j.p += len(word)
	return true
}

json_number :: proc(j: ^Json, dst: [^]u8, at0, cap: int) -> int {
	at := at0
	start := j.p
	if j.p < j.n && j.s[j.p] == '-' {
		j.p += 1
	}
	if j.p >= j.n {
		json_fail(j, "Short number")
		return at
	}
	if j.s[j.p] == '0' {
		j.p += 1
	} else {
		if j.s[j.p] < '1' || j.s[j.p] > '9' {
			json_fail(j, "Expected number")
			return at
		}
		for j.p < j.n && j.s[j.p] >= '0' && j.s[j.p] <= '9' {
			j.p += 1
		}
	}
	if j.p < j.n && j.s[j.p] == '.' {
		j.p += 1
		begin := j.p
		for j.p < j.n && j.s[j.p] >= '0' && j.s[j.p] <= '9' {
			j.p += 1
		}
		if j.p == begin {
			json_fail(j, "Short fraction")
			return at
		}
	}
	if j.p < j.n && (j.s[j.p] == 'e' || j.s[j.p] == 'E') {
		j.p += 1
		if j.p < j.n && (j.s[j.p] == '+' || j.s[j.p] == '-') {
			j.p += 1
		}
		begin := j.p
		for j.p < j.n && j.s[j.p] >= '0' && j.s[j.p] <= '9' {
			j.p += 1
		}
		if j.p == begin {
			json_fail(j, "Short exponent")
			return at
		}
	}
	tok: [128]u8
	tn := j.p - start
	if tn <= 0 || tn >= len(tok) {
		j.over = true
		return at
	}
	for i in 0 ..< tn {
		tok[i] = j.s[start + i]
	}
	tok[tn] = 0
	num := libc.strtod(cast(cstring)&tok[0], nil)
	if num != num || num > 1.7976931348623157e+308 || num < -1.7976931348623157e+308 {
		json_fail(j, "Number overflow")
		return at
	}
	printed: [64]u8
	wrote := libc.snprintf(cast([^]u8)&printed[0], uint(len(printed)), "%.17g", num)
	if wrote <= 0 || int(wrote) >= len(printed) {
		j.over = true
		return at
	}
	for i in 0 ..< int(wrote) {
		at = json_put(j, dst, at, cap, printed[i])
	}
	return at
}

json_value :: proc(j: ^Json, dst: [^]u8, at0, cap, depth: int) -> int {
	at := at0
	if j.bad || j.over {
		return at
	}
	if depth > 32 {
		json_fail(j, "JSON nesting limit")
		return at
	}
	json_ws(j)
	if j.p >= j.n {
		json_fail(j, "Unexpected end")
		return at
	}
	if j.s[j.p] == '"' {
		tmp: [4096]u8
		_, kn := json_str(j, cast([^]u8)&tmp[0], 0, len(tmp))
		if j.bad || j.over || kn < 0 || kn > len(tmp) {
			if kn > len(tmp) {
				j.over = true
			}
			return at
		}
		return json_quote(j, dst, at, cap, cast([^]u8)&tmp[0], kn)
	}
	if json_take(j, '{') {
		if json_take(j, '}') {
			at = json_put(j, dst, at, cap, '{')
			return json_put(j, dst, at, cap, '}')
		}
		ka: [64]int
		kn: [64]int
		va: [64]int
		vn: [64]int
		count := 0
		for {
			if count >= 64 {
				j.over = true
				return at
			}
			ks, klen := json_str(j, j.frag, j.at, j.cap)
			if j.bad || j.over || ks < 0 {
				return at
			}
			j.at = ks + klen
			if !json_take(j, ':') {
				json_fail(j, "Expected colon")
				return at
			}
			for i in 0 ..< count {
				if kn[i] == klen {
					same := true
					for k in 0 ..< klen {
						if j.frag[ka[i] + k] != j.frag[ks + k] {
							same = false
						}
					}
					if same {
						json_fail(j, "Duplicate key")
						return at
					}
				}
			}
			vs := j.at
			j.at = json_value(j, j.frag, j.at, j.cap, depth + 1)
			if j.bad || j.over || j.at < 0 {
				return at
			}
			ka[count] = ks
			kn[count] = klen
			va[count] = vs
			vn[count] = j.at - vs
			count += 1
			if json_take(j, '}') {
				break
			}
			if !json_take(j, ',') {
				json_fail(j, "Expected object separator")
				return at
			}
		}
		order: [64]int
		for i in 0 ..< count {
			order[i] = i
		}
		for i in 1 ..< count {
			item := order[i]
			k := i
			for k > 0 {
				prev := order[k - 1]
				less := false
				n := kn[item]
				if kn[prev] < n {
					n = kn[prev]
				}
				decided := false
				for c in 0 ..< n {
					if j.frag[ka[item] + c] != j.frag[ka[prev] + c] {
						less = j.frag[ka[item] + c] < j.frag[ka[prev] + c]
						decided = true
						break
					}
				}
				if !decided {
					less = kn[item] < kn[prev]
				}
				if !less {
					break
				}
				order[k] = prev
				k -= 1
			}
			order[k] = item
		}
		at = json_put(j, dst, at, cap, '{')
		for i in 0 ..< count {
			if i > 0 {
				at = json_put(j, dst, at, cap, ',')
			}
			id := order[i]
			at = json_quote(j, dst, at, cap, cast([^]u8)(uintptr(j.frag) + uintptr(ka[id])), kn[id])
			at = json_put(j, dst, at, cap, ':')
			for c in 0 ..< vn[id] {
				at = json_put(j, dst, at, cap, j.frag[va[id] + c])
			}
		}
		return json_put(j, dst, at, cap, '}')
	}
	if json_take(j, '[') {
		if json_take(j, ']') {
			at = json_put(j, dst, at, cap, '[')
			return json_put(j, dst, at, cap, ']')
		}
		va: [256]int
		vn: [256]int
		count := 0
		for {
			if count >= 256 {
				j.over = true
				return at
			}
			vs := j.at
			j.at = json_value(j, j.frag, j.at, j.cap, depth + 1)
			if j.bad || j.over || j.at < 0 {
				return at
			}
			va[count] = vs
			vn[count] = j.at - vs
			count += 1
			if json_take(j, ']') {
				break
			}
			if !json_take(j, ',') {
				json_fail(j, "Expected array separator")
				return at
			}
		}
		at = json_put(j, dst, at, cap, '[')
		for i in 0 ..< count {
			if i > 0 {
				at = json_put(j, dst, at, cap, ',')
			}
			for c in 0 ..< vn[i] {
				at = json_put(j, dst, at, cap, j.frag[va[i] + c])
			}
		}
		return json_put(j, dst, at, cap, ']')
	}
	json_ws(j)
	if json_lit(j, "null") {
		word := "null"
		raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(word))
		for i in 0 ..< 4 {
			at = json_put(j, dst, at, cap, raw[i])
		}
		return at
	}
	if json_lit(j, "true") {
		word := "true"
		raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(word))
		for i in 0 ..< 4 {
			at = json_put(j, dst, at, cap, raw[i])
		}
		return at
	}
	if json_lit(j, "false") {
		word := "false"
		raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(word))
		for i in 0 ..< 5 {
			at = json_put(j, dst, at, cap, raw[i])
		}
		return at
	}
	return json_number(j, dst, at, cap)
}

@(export)
content_json_parse :: proc(text: [^]u8, n: c.int, out: [^]u8, out_cap: c.int, out_n: ^c.int, err: [^]u8, err_cap: c.int, err_n, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if out_n != nil {
		out_n^ = 0
	}
	if err_n != nil {
		err_n^ = 0
	}
	if fail == nil || out_n == nil || err_n == nil || out == nil || err == nil || n < 0 || int(n) > 65536 || (n > 0 && text == nil) {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	frag: [65536]u8
	j := Json{s = text, n = int(n), frag = cast([^]u8)&frag[0], cap = len(frag)}
	if n == 0 {
		j.s = cast([^]u8)&frag[0]
	}
	end := json_value(&j, out, 0, int(out_cap), 0)
	if j.over || end < 0 {
		fail^ = 1
		return
	}
	if j.bad {
		if j.err_n >= int(err_cap) {
			fail^ = 1
			return
		}
		for i in 0 ..< j.err_n {
			err[i] = j.err[i]
		}
		err_n^ = c.int(j.err_n)
		return
	}
	json_ws(&j)
	if j.p != j.n {
		json_fail(&j, "Trailing JSON input")
		if j.over || j.err_n >= int(err_cap) {
			fail^ = 1
			return
		}
		for i in 0 ..< j.err_n {
			err[i] = j.err[i]
		}
		err_n^ = c.int(j.err_n)
		return
	}
	out_n^ = c.int(end)
}
