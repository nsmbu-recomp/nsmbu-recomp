package host

import "core:c"

font_ok :: proc(n, at, len: int) -> bool {
	return at >= 0 && len >= 0 && at <= n && len <= n - at
}

font_u16 :: proc(d: [^]u8, n: int, at: int, big: bool) -> u32 {
	if !font_ok(n, at, 2) {
		return 0
	}
	hi := u32(d[at])
	lo := u32(d[at + 1])
	if big {
		return hi << 8 | lo
	}
	return lo << 8 | hi
}

font_u32 :: proc(d: [^]u8, n: int, at: int, big: bool) -> u32 {
	if !font_ok(n, at, 4) {
		return 0
	}
	b0 := u32(d[at])
	b1 := u32(d[at + 1])
	b2 := u32(d[at + 2])
	b3 := u32(d[at + 3])
	if big {
		return b0 << 24 | b1 << 16 | b2 << 8 | b3
	}
	return b3 << 24 | b2 << 16 | b1 << 8 | b0
}

font_tag :: proc(d: [^]u8, at: int, a, b, c0, e: u8) -> bool {
	return d[at] == a && d[at + 1] == b && d[at + 2] == c0 && d[at + 3] == e
}

font_push :: proc(cps: [^]u32, cap: int, count: ^int, cp: u32) -> bool {
	if count^ >= cap || count^ < 0 {
		return false
	}
	cps[count^] = cp
	count^ += 1
	return true
}

font_each :: proc(cps: [^]u32, cap: int, count: ^int, data: [^]u8, n: int, p: int, first, last, method: u32, big: bool) -> bool {
	if first > last {
		return true
	}
	cp := first
	for {
		if method == 0 {
			if !font_push(cps, cap, count, cp) {
				return false
			}
		} else if method == 1 {
			at := p + int(cp - first) * 2
			if font_ok(n, at, 2) && font_u16(data, n, at, big) != 0xFFFF {
				if !font_push(cps, cap, count, cp) {
					return false
				}
			}
		}
		if cp == last {
			return true
		}
		cp += 1
	}
}

@(export)
game_font_parse_bffnt :: proc(data: [^]u8, size: c.size_t, cps: [^]u32, cap: c.int, out_n: ^c.int, out_ok: ^c.int) {
	if out_n == nil || out_ok == nil {
		return
	}
	out_n^ = 0
	out_ok^ = 0
	n := int(size)
	if data == nil || n < 0x14 || int(size) != n {
		return
	}
	if !font_tag(data, 0, 'F', 'F', 'N', 'T') && !font_tag(data, 0, 'C', 'F', 'N', 'T') {
		return
	}
	big := data[4] == 0xFE
	finf := int(font_u16(data, n, 6, big))
	if !font_ok(n, finf, 32) || !font_tag(data, finf, 'F', 'I', 'N', 'F') {
		return
	}
	cmap := int(font_u32(data, n, finf + 0x1C, big))
	count := 0
	room := int(cap)
	for _ in 0 ..< 4096 {
		if cmap < 8 {
			out_n^ = c.int(count)
			out_ok^ = 1
			return
		}
		b := cmap - 8
		if !font_ok(n, b, 20) || !font_tag(data, b, 'C', 'M', 'A', 'P') {
			out_n^ = c.int(count)
			return
		}
		first := font_u16(data, n, b + 8, big)
		last := font_u16(data, n, b + 10, big)
		method := font_u16(data, n, b + 12, big)
		p := b + 20
		if method == 0 || method == 1 {
			if !font_each(cps, room, &count, data, n, p, first, last, method, big) {
				out_n^ = -1
				out_ok^ = 0
				return
			}
		} else if method == 2 {
			pairs := font_u16(data, n, p, big)
			k: u32 = 0
			for k < pairs {
				at := p + 2 + int(k) * 4
				if !font_ok(n, at, 4) {
					break
				}
				if !font_push(cps, room, &count, font_u16(data, n, at, big)) {
					out_n^ = -1
					out_ok^ = 0
					return
				}
				k += 1
			}
		}
		cmap = int(font_u32(data, n, b + 16, big))
	}
	out_n^ = c.int(count)
	out_ok^ = 1
}
