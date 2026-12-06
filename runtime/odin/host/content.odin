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
