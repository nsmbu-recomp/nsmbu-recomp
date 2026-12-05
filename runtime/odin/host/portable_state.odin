package host

import "core:c"

@(private = "file")
crc32_table: [256]u32

@(private = "file")
crc32_table_ready: bool

crc32_init_table :: proc() {
	if crc32_table_ready {
		return
	}
	for i in 0 ..< 256 {
		c: u32 = u32(i)
		for _ in 0 ..< 8 {
			if c & 1 != 0 {
				c = 0xEDB88320 ~ (c >> 1)
			} else {
				c >>= 1
			}
		}
		crc32_table[i] = c
	}
	crc32_table_ready = true
}

@(export)
pstate_crc32 :: proc(data: [^]u8, n: c.size_t, crc: u32) -> u32 {
	if data == nil || n == 0 {
		return crc
	}
	crc32_init_table()
	c := ~crc
	for i in 0 ..< n {
		c = crc32_table[(c ~ u32(data[i])) & 0xFF] ~ (c >> 8)
	}
	return ~c
}
