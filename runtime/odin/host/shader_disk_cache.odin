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