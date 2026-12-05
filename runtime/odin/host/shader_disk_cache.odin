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

MAX_SPIRV_WORDS :: 1024 * 1024

@(private="file")
disk_spirv_valid_body :: proc(words: [^]u32, count: c.int) -> bool {
	if count < 5 || count > MAX_SPIRV_WORDS {
		return false
	}
	if words[0] != 0x07230203 {
		return false
	}
	if words[1] != 0x00010300 {
		return false
	}
	if words[3] == 0 {
		return false
	}
	if words[3] > 0x400000 {
		return false
	}
	if words[4] != 0 {
		return false
	}
	i: c.int = 5
	for i < count {
		length := c.int(words[i] >> 16)
		if length == 0 {
			return false
		}
		remaining := count - i
		if length > remaining {
			return false
		}
		i += length
	}
	return count > 5
}

@(private="file")
disk_take_body :: proc(data: [^]u8, offset: c.int, bytes: c.int) -> u64 {
	value: u64 = 0
	for i in 0 ..< bytes {
		value |= u64(data[offset + i]) << u64(i * 8)
	}
	return value
}

@(export)
gfx_disk_take :: proc(data: [^]u8, data_len: c.int, offset: c.int, bytes: c.int, ok: ^c.bool, value: ^u64, new_offset: ^c.int) {
	if ok == nil || value == nil || new_offset == nil do return
	if bytes < 0 || bytes > 8 do return
	if offset < 0 || data_len < 0 do return
	if data == nil && data_len > 0 do return
	if offset > data_len || bytes > data_len - offset {
		ok^ = false
		value^ = 0
		new_offset^ = offset
		return
	}
	ok^ = true
	value^ = disk_take_body(data, offset, bytes)
	new_offset^ = offset + bytes
}

RECORD_HEADER_BYTES :: 40

@(private="file")
disk_record_bytes_body :: proc(word_count: u64, new_words: bool) -> u64 {
	if !new_words {
		return RECORD_HEADER_BYTES
	}
	product, _ := intrinsics.overflow_mul(word_count, u64(4))
	sum, _ := intrinsics.overflow_add(RECORD_HEADER_BYTES, product)
	return sum
}

@(export)
gfx_disk_record_bytes :: proc(word_count: u64, new_words: c.bool, out: ^u64) {
	if out == nil do return
	out^ = disk_record_bytes_body(word_count, bool(new_words))
}

@(export)
gfx_disk_spirv_valid :: proc(words: [^]u32, count: c.int, out: ^c.bool) {
	if out == nil do return
	if count < 0 do return
	if words == nil && count > 0 do return
	if words == nil {
		out^ = false
		return
	}
	out^ = disk_spirv_valid_body(words, count)
}