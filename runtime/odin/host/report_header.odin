package host

import "core:c"
import "core:c/libc"

@(export)
report_driver_version :: proc(vendor, v: c.uint32_t, windows: c.int, out: [^]u8, cap: c.size_t, mode: ^c.int) {
	if mode == nil {
		return
	}
	mode^ = 2
	if out == nil || cap < 8 {
		return
	}
	word := u32(v)
	if vendor == 0x10DE {
		libc.snprintf(out, cap, "%u.%u.%u.%u", c.uint(word >> 22), c.uint((word >> 14) & 0xff), c.uint((word >> 6) & 0xff), c.uint(word & 0x3f))
	} else if vendor == 0x8086 && windows != 0 {
		libc.snprintf(out, cap, "%u.%u", c.uint(word >> 14), c.uint(word & 0x3fff))
	} else {
		libc.snprintf(out, cap, "%u.%u.%u", c.uint(word >> 22), c.uint((word >> 12) & 0x3ff), c.uint(word & 0xfff))
	}
	mode^ = 1
}

pretty_prefix :: proc(text: [^]u8, at, n: int) -> bool {
	key := "PRETTY_NAME="
	if n < 12 {
		return false
	}
	for i in 0 ..< 12 {
		if text[at + i] != key[i] {
			return false
		}
	}
	return true
}

@(export)
report_pretty_name :: proc(text: [^]u8, n: c.size_t, out: [^]u8, cap: c.size_t, mode: ^c.int) {
	if mode == nil {
		return
	}
	mode^ = 2
	if out == nil || cap < 1 {
		return
	}
	out[0] = 0
	nn := int(n)
	if text == nil || nn <= 0 {
		mode^ = 1
		return
	}
	pos := 0
	for pos < nn {
		end := pos
		for end < nn && text[end] != '\n' {
			end += 1
		}
		line_n := end - pos
		if pretty_prefix(text, pos, line_n) {
			vn := line_n - 12
			if vn > 4095 {
				return
			}
			raw: [4096]u8
			for i in 0 ..< vn {
				raw[i] = text[pos + 12 + i]
			}
			for vn > 0 && (raw[vn - 1] == '\r' || raw[vn - 1] == ' ') {
				vn -= 1
			}
			if vn >= 2 && (raw[0] == '"' || raw[0] == '\'') && raw[vn - 1] == raw[0] {
				q := raw[0]
				built: [4096]u8
				k := 0
				i := 1
				for i + 1 < vn {
					if q == '"' && raw[i] == '\\' && i + 2 < vn {
						i += 1
					}
					if k >= 4095 {
						return
					}
					built[k] = raw[i]
					k += 1
					i += 1
				}
				if k + 1 > int(cap) {
					return
				}
				for j in 0 ..< k {
					out[j] = built[j]
				}
				out[k] = 0
				mode^ = 1
				return
			}
			if vn + 1 > int(cap) {
				return
			}
			for j in 0 ..< vn {
				out[j] = raw[j]
			}
			out[vn] = 0
			mode^ = 1
			return
		}
		pos = end + 1
	}
	mode^ = 1
}
