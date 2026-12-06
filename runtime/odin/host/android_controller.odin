package host

import "core:c"

put_raw :: proc(out: [^]u8, cap: int, used: ^int, src: [^]u8, from, n: int) -> bool {
	if n < 0 || used^ + n >= cap {
		return false
	}
	for i in 0 ..< n {
		out[used^] = src[from + i]
		used^ += 1
	}
	return true
}

put_text :: proc(out: [^]u8, cap: int, used: ^int, text: string) -> bool {
	raw := raw_data(text)
	return put_raw(out, cap, used, ([^]u8)(cast(uintptr)cast(rawptr)raw), 0, len(text))
}

find_byte :: proc(raw: [^]u8, n, from: int, ch: u8) -> int {
	for i in from ..< n {
		if raw[i] == ch {
			return i
		}
	}
	return -1
}

has_leftx :: proc(raw: [^]u8, n: int) -> bool {
	needle := "leftx:"
	if n < len(needle) {
		return false
	}
	last := n - len(needle)
	for i in 0 ..= last {
		match := true
		for j in 0 ..< len(needle) {
			if raw[i + j] != needle[j] {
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

key_skipped :: proc(raw: [^]u8, at, key_len: int) -> bool {
	if key_len == 1 {
		ch := raw[at]
		return ch == 'a' || ch == 'b' || ch == 'x' || ch == 'y'
	}
	return key_len == 4 && raw[at] == 'f' && raw[at + 1] == 'a' && raw[at + 2] == 'c' && raw[at + 3] == 'e'
}

// A mapping that already names leftx stays as it is. Any other mapping gains the six stick axes.
finish_axes :: proc(out: [^]u8, cap: int, used: ^int) -> bool {
	if has_leftx(out, used^) {
		out[used^] = 0
		return true
	}
	if used^ > 0 && out[used^ - 1] != ',' {
		if !put_text(out, cap, used, ",") {
			return false
		}
	}
	axes := "leftx:a0,lefty:a1,rightx:a2,righty:a3,lefttrigger:a4,righttrigger:a5,"
	if !put_text(out, cap, used, axes) {
		return false
	}
	out[used^] = 0
	return true
}

@(export)
android_mapping :: proc(vendor, product: c.uint16_t, original: cstring, out: [^]u8, cap: c.int, out_n: ^c.int) {
	if out_n != nil {
		out_n^ = -1
	}
	if out == nil || out_n == nil || cap < 2 {
		return
	}
	src: [^]u8 = nil
	n := 0
	if original != nil {
		src = ([^]u8)(cast(uintptr)cast(rawptr)original)
		for src[n] != 0 {
			n += 1
		}
	}
	limit := int(cap)
	used := 0
	if vendor != 0x2020 {
		if n > 0 && !put_raw(out, limit, &used, src, 0, n) {
			return
		}
		out[used] = 0
		out_n^ = c.int(used)
		return
	}
	first := -1
	second := -1
	if src != nil {
		first = find_byte(src, n, 0, ',')
		if first >= 0 {
			second = find_byte(src, n, first + 1, ',')
		}
	}
	if product != 0x0111 || second < 0 {
		if n > 0 && !put_raw(out, limit, &used, src, 0, n) {
			return
		}
		if !finish_axes(out, limit, &used) {
			return
		}
		out_n^ = c.int(used)
		return
	}
	if !put_raw(out, limit, &used, src, 0, second + 1) {
		return
	}
	start := second + 1
	for start < n {
		end := find_byte(src, n, start, ',')
		token_len := n - start
		if end >= 0 {
			token_len = end - start
		}
		colon := find_byte(src, start + token_len, start, ':')
		key_len := token_len
		if colon >= 0 {
			key_len = colon - start
		}
		if token_len > 0 && !key_skipped(src, start, key_len) {
			if !put_raw(out, limit, &used, src, start, token_len) || !put_text(out, limit, &used, ",") {
				return
			}
		}
		if end < 0 {
			break
		}
		start = end + 1
	}
	face := "a:b1,b:b0,x:b3,y:b2,face:bayx,"
	if !put_text(out, limit, &used, face) || !finish_axes(out, limit, &used) {
		return
	}
	out_n^ = c.int(used)
}
