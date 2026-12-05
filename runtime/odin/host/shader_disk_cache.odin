package host

import "core:c"
import "base:intrinsics"

FNV_OFFSET_BASIS :: u64(14695981039346656037)
FNV_PRIME        :: u64(1099511628211)

@(private="file")
disk_checksum_body :: proc(p: [^]u8, n: c.int) -> u64 {
	h := FNV_OFFSET_BASIS
	if n <= 0 {
		return h
	}
	for i in 0 ..< n {
		h ~= u64(p[i])
		product, _ := intrinsics.overflow_mul(h, FNV_PRIME)
		h = product
	}
	return h
}

@(export)
gfx_disk_checksum :: proc(p: [^]u8, n: c.int, out: ^u64) {
	if out == nil do return
	if n < 0 do return
	if p == nil && n > 0 do return
	out^ = disk_checksum_body(p, n)
}

@(private="file")
disk_put_body :: proc(value: u64, bytes: c.int, dst: [^]u8) {
	for i in 0 ..< bytes {
		dst[i] = u8(value >> u64(i * 8))
	}
}

@(export)
gfx_disk_put :: proc(value: u64, bytes: c.int, dst: [^]u8, dst_cap: c.int, n: ^c.int) {
	if n == nil do return
	if bytes < 0 || bytes > 8 do return
	if bytes > 0 && dst == nil do return
	if dst_cap < bytes do return
	if bytes > 0 {
		disk_put_body(value, bytes, dst)
	}
	n^ = bytes
}