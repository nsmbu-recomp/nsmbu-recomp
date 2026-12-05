package host

import "core:c"

@(export)
interp_picture_snapshot :: proc(live: [^]u8, n: c.size_t, dst: [^]u8, dst_cap: c.size_t, out_n: ^c.size_t) -> c.bool {
	if out_n == nil {
		return false
	}
	if live == nil || n == 0 {
		out_n^ = 0
		return true
	}
	if dst == nil || dst_cap < n {
		return false
	}
	for i in 0 ..< int(n) {
		dst[i] = live[i]
	}
	out_n^ = n
	return true
}

@(export)
interp_picture_copied_is :: proc(bytes: [^]u8, bytes_n: c.size_t, submitted: [^]u8, n: c.size_t) -> c.bool {
	if submitted == nil || bytes_n != n {
		return false
	}
	if n == 0 {
		return true
	}
	if bytes == nil {
		return false
	}
	for i in 0 ..< int(n) {
		if bytes[i] != submitted[i] {
			return false
		}
	}
	return true
}