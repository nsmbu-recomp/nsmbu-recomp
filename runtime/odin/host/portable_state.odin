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

@(private = "file")
nsmbu_seal_crc :: proc(block: [^]u8, offset: int, payload: int) {
	crc := pstate_crc32(block[offset:], c.size_t(payload), 0)
	at := offset + payload
	block[at + 0] = u8(crc >> 24)
	block[at + 1] = u8(crc >> 16)
	block[at + 2] = u8(crc >> 8)
	block[at + 3] = u8(crc)
}

@(export)
pstate_seal_nsmbu_savedata :: proc(block: [^]u8, n: c.size_t) {
	if block == nil || n != 0xB134 {
		return
	}
	nsmbu_seal_crc(block, 0, 0xC)
	for i in 0 ..< 6 {
		nsmbu_seal_crc(block, 0x10 + i * 0x204, 0x200)
	}
	for i in 0 ..< 6 {
		nsmbu_seal_crc(block, 0xC28 + i * 0x204, 0x200)
	}
	nsmbu_seal_crc(block, 0x1840, 0x3608)
	nsmbu_seal_crc(block, 0x4E4C, 0xA4)
	nsmbu_seal_crc(block, 0x4EF4, 0x5F34)
	nsmbu_seal_crc(block, 0xAE2C, 0x90)
	nsmbu_seal_crc(block, 0xAEC0, 0x270)
}

@(private = "file")
nsmbu_block_crc_ok :: proc(data: [^]u8, offset: int, payload: int) -> bool {
	at := offset + payload
	stored :=
		u32(data[at]) << 24 |
		u32(data[at + 1]) << 16 |
		u32(data[at + 2]) << 8 |
		u32(data[at + 3])
	return stored == pstate_crc32(data[offset:], c.size_t(payload), 0)
}

@(export)
pstate_nsmbu_savedata_ok :: proc(data: [^]u8, n: c.size_t) -> c.bool {
	if data == nil || n != 0xB134 {
		return false
	}
	if data[0] != 'R' || data[1] != 'P' || data[2] != 'S' || data[3] != 'D' {
		return false
	}
	if data[4] != 1 || data[5] != 0 {
		return false
	}
	if !nsmbu_block_crc_ok(data, 0, 0xC) {
		return false
	}
	for i in 0 ..< 6 {
		if !nsmbu_block_crc_ok(data, 0x10 + i * 0x204, 0x200) {
			return false
		}
		if !nsmbu_block_crc_ok(data, 0xC28 + i * 0x204, 0x200) {
			return false
		}
	}
	if !nsmbu_block_crc_ok(data, 0x1840, 0x3608) {
		return false
	}
	if !nsmbu_block_crc_ok(data, 0x4E4C, 0xA4) {
		return false
	}
	if !nsmbu_block_crc_ok(data, 0x4EF4, 0x5F34) {
		return false
	}
	if !nsmbu_block_crc_ok(data, 0xAE2C, 0x90) {
		return false
	}
	if !nsmbu_block_crc_ok(data, 0xAEC0, 0x270) {
		return false
	}
	return true
}
