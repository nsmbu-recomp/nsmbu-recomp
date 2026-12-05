package host

import "core:c"
import "core:c/libc"

MEMBER :: "float passDepth [[depth(any)]];"
WRITE  :: "out.passDepth = "
PASSDEPTH :: "passDepth"

find_bytes :: proc(hay: [^]u8, hlen: int, needle: string, start: int) -> int {
	nlen := len(needle)
	if nlen == 0 {
		if start <= hlen do return start
		return -1
	}
	if start < 0 || hlen < start + nlen do return -1
	limit := hlen - nlen
	for i in start ..= limit {
		match := true
		for j in 0 ..< nlen {
			if hay[i + j] != cast(u8)needle[j] {
				match = false
				break
			}
		}
		if match do return i
	}
	return -1
}

erase_at :: proc(buf: [^]u8, len: ^int, at, count: int) {
	if count <= 0 do return
	rest := len^ - (at + count)
	if rest > 0 {
		base := cast(uintptr)buf
		libc.memmove(cast(rawptr)(base + uintptr(at)), cast(rawptr)(base + uintptr(at + count)), c.size_t(rest))
	}
	len^ -= count
}

fail_out :: proc(
	src: [^]u8,
	n: c.int,
	out_ok: ^c.bool,
	out_buf: [^]u8,
	out_cap: c.int,
	out_len: ^c.int,
) {
	out_ok^ = false
	out_len^ = n
	if out_buf != nil && out_cap >= n && n > 0 && src != nil {
		libc.memcpy(out_buf, src, c.size_t(n))
	}
}

@(export)
gfx_msl_has_depth :: proc(src: [^]u8, n: c.int, out: ^c.bool) {
	if out == nil {
		return
	}
	if n < 0 || (n > 0 && src == nil) {
		out^ = false
		return
	}
	out^ = c.bool(find_bytes(src, int(n), MEMBER, 0) >= 0)
}

@(export)
gfx_msl_strip_depth :: proc(
	src: [^]u8,
	n: c.int,
	out_ok: ^c.bool,
	out_buf: [^]u8,
	out_cap: c.int,
	out_len: ^c.int,
) {
	if out_ok == nil || out_len == nil do return
	if n < 0 || (n > 0 && src == nil) {
		out_ok^ = false
		out_len^ = 0
		return
	}

	copy: [^]u8 = nil
	if n > 0 {
		copy = cast([^]u8) libc.malloc(c.size_t(n))
		if copy == nil {
			fail_out(src, n, out_ok, out_buf, out_cap, out_len)
			return
		}
		libc.memcpy(copy, src, c.size_t(n))
	}
	defer if copy != nil do libc.free(cast(rawptr) copy)

	cur_len := int(n)
	member_at := find_bytes(copy, cur_len, MEMBER, 0)
	if member_at < 0 {
		fail_out(src, n, out_ok, out_buf, out_cap, out_len)
		return
	}
	second := find_bytes(copy, cur_len, MEMBER, member_at + len(MEMBER))
	if second >= 0 {
		fail_out(src, n, out_ok, out_buf, out_cap, out_len)
		return
	}
	erase_at(copy, &cur_len, member_at, len(MEMBER))

	at := find_bytes(copy, cur_len, WRITE, 0)
	for at >= 0 {
		end := -1
		for i in at ..< cur_len {
			if copy[i] == ';' {
				end = i
				break
			}
		}
		if end < 0 {
			fail_out(src, n, out_ok, out_buf, out_cap, out_len)
			return
		}
		erase_at(copy, &cur_len, at, end + 1 - at)
		at = find_bytes(copy, cur_len, WRITE, at)
	}

	if find_bytes(copy, cur_len, PASSDEPTH, 0) >= 0 {
		fail_out(src, n, out_ok, out_buf, out_cap, out_len)
		return
	}

	out_ok^ = true
	out_len^ = c.int(cur_len)
	if out_buf != nil && int(out_cap) >= cur_len && cur_len > 0 {
		libc.memcpy(out_buf, copy, c.size_t(cur_len))
	}
}