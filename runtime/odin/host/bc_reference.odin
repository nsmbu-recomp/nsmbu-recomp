package host

import "core:c"

@(private = "file")
bc_word :: proc(block: [^]u8, color_off, n: int) -> u32 {
	return u32(block[color_off + n]) | (u32(block[color_off + n + 1]) << 8)
}

@(private = "file")
bc_signed_endpoint :: proc(v: u8) -> i32 {
	sv := i32(i8(v))
	if sv < -127 {
		return -127
	}
	return sv
}

@(private = "file")
bc_channel :: proc(block: [^]u8, base: int, pixel_index: u32, sign: bool) -> u8 {
	a, b: i32
	if sign {
		a = bc_signed_endpoint(block[base + 0])
		b = bc_signed_endpoint(block[base + 1])
	} else {
		a = i32(block[base + 0])
		b = i32(block[base + 1])
	}
	bits: u64 = 0
	for n in 0 ..< 6 {
		shift := u64(8 * u64(n))
		bits |= u64(block[base + 2 + n]) << shift
	}
	i := u32((bits >> u64(3 * u64(pixel_index))) & 7)
	ch: i32
	if i == 0 {
		ch = a
	} else if i == 1 {
		ch = b
	} else if a > b {
		ch = ((8 - i32(i)) * a + (i32(i) - 1) * b) / 7
	} else if i < 6 {
		ch = ((6 - i32(i)) * a + (i32(i) - 1) * b) / 5
	} else if i == 6 {
		if sign {
			ch = -127
		} else {
			ch = 0
		}
	} else {
		if sign {
			ch = 127
		} else {
			ch = 255
		}
	}
	return u8(ch)
}

@(private = "file")
bc_expand_component :: proc(value: i32, n: int) -> i32 {
	v := u32(value)
	if n == 1 {
		return i32((v << 2) | (v >> 4))
	}
	return i32((v << 3) | (v >> 2))
}

@(private = "file")
bc_color_component :: proc(comp_a, comp_b: i32, index: u32, c0, c1, t: u32) -> u8 {
	if index == 0 {
		return u8(comp_a)
	}
	if index == 1 {
		return u8(comp_b)
	}
	if c0 > c1 || t != 1 {
		if index == 2 {
			return u8((2 * comp_a + comp_b) / 3)
		}
		return u8((comp_a + 2 * comp_b) / 3)
	}
	if index == 2 {
		return u8((comp_a + comp_b) / 2)
	}
	return 0
}

@(private = "file")
bc_pixel_impl :: proc(
	block: [^]u8,
	block_len: c.int,
	bc_type: c.uint,
	sign: c.bool,
	pixel_index: c.uint,
	out: [^]u8,
) {
	out[0] = 0
	out[1] = 0
	out[2] = 0
	if sign {
		out[3] = 127
	} else {
		out[3] = 255
	}

	t := u32(bc_type)
	pix := u32(pixel_index)

	if t >= 4 {
		out[0] = bc_channel(block, 0, pix, bool(sign))
		if t == 5 {
			out[1] = bc_channel(block, 8, pix, bool(sign))
		}
		return
	}

	color_off := 0
	if t != 1 {
		color_off = 8
	}

	c0 := bc_word(block, color_off, 0)
	c1 := bc_word(block, color_off, 2)

	a0 := i32(c0 >> 11)
	a1 := i32((c0 >> 5) & 63)
	a2 := i32(c0 & 31)
	b0 := i32(c1 >> 11)
	b1 := i32((c1 >> 5) & 63)
	b2 := i32(c1 & 31)

	a0 = bc_expand_component(a0, 0)
	a1 = bc_expand_component(a1, 1)
	a2 = bc_expand_component(a2, 2)
	b0 = bc_expand_component(b0, 0)
	b1 = bc_expand_component(b1, 1)
	b2 = bc_expand_component(b2, 2)

	idx_byte := block[color_off + 4 + int(pix / 4)]
	shift := 2 * (pix % 4)
	i := u32((u32(idx_byte) >> shift) & 3)

	out[0] = bc_color_component(a0, b0, i, c0, c1, t)
	out[1] = bc_color_component(a1, b1, i, c0, c1, t)
	out[2] = bc_color_component(a2, b2, i, c0, c1, t)

	if t == 1 && c0 <= c1 && i == 3 {
		out[3] = 0
	}
	if t == 2 {
		alpha_byte := block[int(pix / 2)]
		ashift := 4 * (pix % 2)
		out[3] = u8((u32(alpha_byte) >> ashift) & 15) * 17
	}
	if t == 3 {
		out[3] = bc_channel(block, 0, pix, false)
	}
}

@(private = "file")
bc_channel_int :: proc(block: [^]u8, pixel_index: u32, sign: bool) -> i32 {
	a, b: i32
	if sign {
		a = bc_signed_endpoint(block[0])
		b = bc_signed_endpoint(block[1])
	} else {
		a = i32(block[0])
		b = i32(block[1])
	}
	bits: u64 = 0
	for n in 0 ..< 6 {
		shift := u64(8 * u64(n))
		bits |= u64(block[2 + n]) << shift
	}
	i := u32((bits >> u64(3 * u64(pixel_index))) & 7)
	if i == 0 {
		return a
	}
	if i == 1 {
		return b
	}
	if a > b {
		return ((8 - i32(i)) * a + (i32(i) - 1) * b) / 7
	}
	if i < 6 {
		return ((6 - i32(i)) * a + (i32(i) - 1) * b) / 5
	}
	if i == 6 {
		if sign {
			return -127
		}
		return 0
	}
	if sign {
		return 127
	}
	return 255
}

@(export)
gfx_bc_channel :: proc(
	block: [^]u8,
	block_len: c.int,
	pixel_index: c.uint,
	sign: c.bool,
	out: ^c.int,
) {
	if out == nil {
		return
	}
	if block == nil {
		return
	}
	if block_len < 8 {
		return
	}
	out^ = bc_channel_int(block, u32(pixel_index), bool(sign))
}

@(export)
gfx_bc_pixel :: proc(
	block: [^]u8,
	block_len: c.int,
	bc_type: c.uint,
	sign: c.bool,
	pixel_index: c.uint,
	out: [^]u8,
) {
	if out == nil {
		return
	}
	if block == nil {
		return
	}
	if block_len < 8 {
		return
	}

	t := u32(bc_type)
	if t >= 4 {
		if t == 5 && block_len < 16 {
			return
		}
		bc_pixel_impl(block, block_len, bc_type, sign, pixel_index, out)
		return
	}

	color_off := 0
	if t != 1 {
		color_off = 8
	}
	if color_off == 8 && block_len < 16 {
		return
	}

	bc_pixel_impl(block, block_len, bc_type, sign, pixel_index, out)
}

@(private = "file")
bc_block_bytes :: proc(t: u32) -> int {
	if t == 1 || t == 4 {
		return 8
	}
	return 16
}

@(export)
gfx_bc_block_bytes :: proc(bc_type: c.uint, out: ^c.uint) {
	if out == nil {
		return
	}
	out^ = c.uint(bc_block_bytes(u32(bc_type)))
}

@(export)
gfx_bc_decode :: proc(
	blocks: [^]u8,
	blocks_len: c.int,
	w, h, slices, mode: c.uint,
	out: [^]u8,
	out_cap: c.int,
	out_len: ^c.int,
	status: ^c.int,
) {
	if out_len == nil || status == nil {
		return
	}
	if blocks == nil && blocks_len > 0 {
		return
	}

	bc_type := u32(mode & 255)
	sign := (mode & 256) != 0

	if bc_type < 1 || bc_type > 5 || w == 0 || h == 0 || slices == 0 {
		status^ = 1
		out_len^ = 0
		return
	}

	bx := (u32(w) + 3) / 4
	by := (u32(h) + 3) / 4
	blk_sz := bc_block_bytes(bc_type)
	expected := i64(bx) * i64(by) * i64(slices) * i64(blk_sz)
	if i64(blocks_len) != expected {
		status^ = 2
		out_len^ = 0
		return
	}

	result_len := i64(w) * i64(h) * i64(slices) * 4
	if out == nil {
		out_len^ = c.int(result_len)
		status^ = 0
		return
	}
	if i64(out_cap) < result_len {
		status^ = 1
		out_len^ = 0
		return
	}

	for z in 0 ..< int(slices) {
		for y in 0 ..< int(h) {
			for x in 0 ..< int(w) {
				block_idx :=
					((i64(z) * i64(by) + i64(y / 4)) * i64(bx) + i64(x / 4)) * i64(blk_sz)
				pixel_index := u32((y % 4) * 4 + (x % 4))
				pixel_buf: [4]u8
				bc_pixel_impl(
					([^]u8)(&blocks[int(block_idx)]),
					c.int(blk_sz),
					c.uint(bc_type),
					c.bool(sign),
					c.uint(pixel_index),
					&pixel_buf[0],
				)
				out_off := int(((i64(z) * i64(h) + i64(y)) * i64(w) + i64(x)) * 4)
				out[out_off + 0] = pixel_buf[0]
				out[out_off + 1] = pixel_buf[1]
				out[out_off + 2] = pixel_buf[2]
				out[out_off + 3] = pixel_buf[3]
			}
		}
	}

	out_len^ = c.int(result_len)
	status^ = 0
}