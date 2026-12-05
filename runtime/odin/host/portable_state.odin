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

@(export)
pstate_seal_savedata :: proc(block: [^]u8, n: c.size_t) {
	if block == nil || n != 0xA94 {
		return
	}
	sum: u32 = 0
	complement: u32 = 0
	for i in 0 ..< 0xA8C {
		b := u32(block[i])
		sum += b
		complement += ~b
	}
	block[0xA8C] = u8(sum >> 24)
	block[0xA8D] = u8(sum >> 16)
	block[0xA8E] = u8(sum >> 8)
	block[0xA8F] = u8(sum)
	block[0xA90] = u8(complement >> 24)
	block[0xA91] = u8(complement >> 16)
	block[0xA92] = u8(complement >> 8)
	block[0xA93] = u8(complement)
}
