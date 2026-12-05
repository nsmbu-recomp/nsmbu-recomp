package host

import "core:c"

Convert :: enum u8 {
	NONE,
	RGB565,
	RGBA5551,
	ABGR1555,
	RGBA4,
	RG4,
	D24S8,
	D24_R32F,
	X24_8_32F,
}

Kind :: enum u8 {
	FLOAT,
	UINT,
	SINT,
}

PIXEL_UNDEFINED :: u32(0)
R8_UNORM :: u32(9)
R8_SNORM :: u32(10)
R8_UINT :: u32(13)
R8_SINT :: u32(14)
R8G8_UNORM :: u32(16)
R8G8_SNORM :: u32(17)
R8G8_UINT :: u32(20)
R8G8_SINT :: u32(21)
R8G8B8A8_UNORM :: u32(37)
R8G8B8A8_SNORM :: u32(38)
R8G8B8A8_UINT :: u32(41)
R8G8B8A8_SINT :: u32(42)
R8G8B8A8_SRGB :: u32(43)
A2B10G10R10_UNORM_PACK32 :: u32(64)
A2B10G10R10_UINT_PACK32 :: u32(68)
R16_UNORM :: u32(70)
R16_SNORM :: u32(71)
R16_UINT :: u32(74)
R16_SINT :: u32(75)
R16_SFLOAT :: u32(76)
R16G16_UNORM :: u32(77)
R16G16_SNORM :: u32(78)
R16G16_UINT :: u32(81)
R16G16_SINT :: u32(82)
R16G16_SFLOAT :: u32(83)
R16G16B16A16_UNORM :: u32(91)
R16G16B16A16_SNORM :: u32(92)
R16G16B16A16_UINT :: u32(95)
R16G16B16A16_SINT :: u32(96)
R16G16B16A16_SFLOAT :: u32(97)
R32_UINT :: u32(98)
R32_SINT :: u32(99)
R32_SFLOAT :: u32(100)
R32G32_UINT :: u32(101)
R32G32_SINT :: u32(102)
R32G32_SFLOAT :: u32(103)
R32G32B32A32_UINT :: u32(107)
R32G32B32A32_SINT :: u32(108)
R32G32B32A32_SFLOAT :: u32(109)
B10G11R11_UFLOAT_PACK32 :: u32(122)
D16_UNORM :: u32(124)
D32_SFLOAT :: u32(126)
D32_SFLOAT_S8_UINT :: u32(130)
BC1_RGBA_UNORM_BLOCK :: u32(133)
BC1_RGBA_SRGB_BLOCK :: u32(134)
BC2_UNORM_BLOCK :: u32(135)
BC2_SRGB_BLOCK :: u32(136)
BC3_UNORM_BLOCK :: u32(137)
BC3_SRGB_BLOCK :: u32(138)
BC4_UNORM_BLOCK :: u32(139)
BC4_SNORM_BLOCK :: u32(140)
BC5_UNORM_BLOCK :: u32(141)
BC5_SNORM_BLOCK :: u32(142)

@(private = "file")
format_info_write_empty :: proc(
	pixel: ^u32,
	bytes_per_block, host_bytes: ^u32,
	compressed, depth, stencil: ^c.bool,
	convert: ^u8,
	kind: ^u8,
) {
	pixel^ = 0
	bytes_per_block^ = 0
	host_bytes^ = 0
	compressed^ = false
	depth^ = false
	stencil^ = false
	convert^ = u8(Convert.NONE)
	kind^ = u8(Kind.FLOAT)
}

@(private = "file")
format_info_fill_color :: proc(
	pixel: ^u32,
	bytes_per_block, host_bytes: ^u32,
	compressed, depth, stencil: ^c.bool,
	convert: ^u8,
	kind: ^u8,
	px: u32,
	bpb, host_bpb: u32,
	cv: Convert,
	k: Kind,
) {
	pixel^ = px
	bytes_per_block^ = bpb
	host_bytes^ = host_bpb
	convert^ = u8(cv)
	kind^ = u8(k)
	compressed^ = false
	depth^ = false
	stencil^ = false
}

@(private = "file")
format_pick :: proc(is_int, is_signed: bool, unorm, snorm, uint_fmt, sint: u32) -> u32 {
	if is_int {
		if is_signed {
			return sint
		}
		return uint_fmt
	}
	if is_signed {
		return snorm
	}
	return unorm
}

@(private = "file")
format_info_impl :: proc(
	fmt: u32,
	is_depth: c.bool,
	pixel: ^u32,
	bytes_per_block, host_bytes: ^u32,
	compressed, depth, stencil: ^c.bool,
	convert: ^u8,
	kind: ^u8,
) {
	hw := fmt & 0x3F
	is_int := (fmt & 0x100) != 0
	is_signed := (fmt & 0x200) != 0
	is_srgb := (fmt & 0x400) != 0
	kind_val: Kind
	if is_int {
		if is_signed {
			kind_val = .SINT
		} else {
			kind_val = .UINT
		}
	} else {
		kind_val = .FLOAT
	}

	if is_depth {
		depth^ = true
		stencil^ = false
		compressed^ = false
		switch hw {
		case 0x05:
			format_info_fill_color(
				pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
				D16_UNORM, 2, 2, .NONE, .FLOAT,
			)
			depth^ = true
			return
		case 0x0E:
			format_info_fill_color(
				pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
				D32_SFLOAT, 4, 4, .NONE, .FLOAT,
			)
			depth^ = true
			return
		case 0x11, 0x12, 0x13, 0x14:
			pixel^ = D32_SFLOAT_S8_UINT
			stencil^ = true
			bytes_per_block^ = 4
			host_bytes^ = 8
			convert^ = u8(Convert.D24S8)
			kind^ = u8(Kind.FLOAT)
			compressed^ = false
			return
		case 0x1C:
			pixel^ = D32_SFLOAT_S8_UINT
			stencil^ = true
			bytes_per_block^ = 8
			host_bytes^ = 8
			convert^ = u8(Convert.X24_8_32F)
			kind^ = u8(Kind.FLOAT)
			compressed^ = false
			return
		case:
			format_info_write_empty(pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind)
			return
		}
	}

	if (is_int || is_signed) &&
	   (hw == 0x02 || hw == 0x08 || hw == 0x0A || hw == 0x0B || hw == 0x0C || hw == 0x1B) {
		format_info_write_empty(pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind)
		return
	}
	if is_signed && hw == 0x19 {
		format_info_write_empty(pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind)
		return
	}

	switch hw {
	case 0x01:
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			format_pick(is_int, is_signed, R8_UNORM, R8_SNORM, R8_UINT, R8_SINT), 1, 1, .NONE, kind_val,
		)
	case 0x02:
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			R8G8_UNORM, 1, 2, .RG4, kind_val,
		)
	case 0x05:
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			format_pick(is_int, is_signed, R16_UNORM, R16_SNORM, R16_UINT, R16_SINT), 2, 2, .NONE, kind_val,
		)
	case 0x06:
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			R16_SFLOAT, 2, 2, .NONE, .FLOAT,
		)
	case 0x07:
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			format_pick(is_int, is_signed, R8G8_UNORM, R8G8_SNORM, R8G8_UINT, R8G8_SINT), 2, 2, .NONE, kind_val,
		)
	case 0x08:
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			R8G8B8A8_UNORM, 2, 4, .RGB565, kind_val,
		)
	case 0x0A:
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			R8G8B8A8_UNORM, 2, 4, .RGBA5551, kind_val,
		)
	case 0x0B:
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			R8G8B8A8_UNORM, 2, 4, .RGBA4, kind_val,
		)
	case 0x0C:
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			R8G8B8A8_UNORM, 2, 4, .ABGR1555, kind_val,
		)
	case 0x0D:
		px := is_signed ? R32_SINT : R32_UINT
		k := is_signed ? Kind.SINT : Kind.UINT
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			px, 4, 4, .NONE, k,
		)
	case 0x0E:
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			R32_SFLOAT, 4, 4, .NONE, .FLOAT,
		)
	case 0x0F:
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			format_pick(is_int, is_signed, R16G16_UNORM, R16G16_SNORM, R16G16_UINT, R16G16_SINT), 4, 4, .NONE, kind_val,
		)
	case 0x10:
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			R16G16_SFLOAT, 4, 4, .NONE, .FLOAT,
		)
	case 0x16, 0x15:
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			B10G11R11_UFLOAT_PACK32, 4, 4, .NONE, .FLOAT,
		)
	case 0x19:
		px := is_int ? A2B10G10R10_UINT_PACK32 : A2B10G10R10_UNORM_PACK32
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			px, 4, 4, .NONE, kind_val,
		)
	case 0x1A:
		px: u32
		if is_srgb {
			px = R8G8B8A8_SRGB
		} else {
			px = format_pick(is_int, is_signed, R8G8B8A8_UNORM, R8G8B8A8_SNORM, R8G8B8A8_UINT, R8G8B8A8_SINT)
		}
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			px, 4, 4, .NONE, kind_val,
		)
	case 0x1B:
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			A2B10G10R10_UNORM_PACK32, 4, 4, .NONE, kind_val,
		)
	case 0x1D:
		px := is_signed ? R32G32_SINT : R32G32_UINT
		k := is_signed ? Kind.SINT : Kind.UINT
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			px, 8, 8, .NONE, k,
		)
	case 0x1E:
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			R32G32_SFLOAT, 8, 8, .NONE, .FLOAT,
		)
	case 0x1F:
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			format_pick(is_int, is_signed, R16G16B16A16_UNORM, R16G16B16A16_SNORM, R16G16B16A16_UINT, R16G16B16A16_SINT),
			8, 8, .NONE, kind_val,
		)
	case 0x20:
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			R16G16B16A16_SFLOAT, 8, 8, .NONE, .FLOAT,
		)
	case 0x22:
		px := is_signed ? R32G32B32A32_SINT : R32G32B32A32_UINT
		k := is_signed ? Kind.SINT : Kind.UINT
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			px, 16, 16, .NONE, k,
		)
	case 0x23:
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			R32G32B32A32_SFLOAT, 16, 16, .NONE, .FLOAT,
		)
	case 0x31:
		px := is_srgb ? BC1_RGBA_SRGB_BLOCK : BC1_RGBA_UNORM_BLOCK
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			px, 8, 8, .NONE, .FLOAT,
		)
		compressed^ = true
	case 0x32:
		px := is_srgb ? BC2_SRGB_BLOCK : BC2_UNORM_BLOCK
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			px, 16, 16, .NONE, .FLOAT,
		)
		compressed^ = true
	case 0x33:
		px := is_srgb ? BC3_SRGB_BLOCK : BC3_UNORM_BLOCK
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			px, 16, 16, .NONE, .FLOAT,
		)
		compressed^ = true
	case 0x34:
		px := is_signed ? BC4_SNORM_BLOCK : BC4_UNORM_BLOCK
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			px, 8, 8, .NONE, .FLOAT,
		)
		compressed^ = true
	case 0x35:
		px := is_signed ? BC5_SNORM_BLOCK : BC5_UNORM_BLOCK
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			px, 16, 16, .NONE, .FLOAT,
		)
		compressed^ = true
	case 0x11, 0x12, 0x13, 0x14:
		format_info_fill_color(
			pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind,
			R32_SFLOAT, 4, 4, .D24_R32F, .FLOAT,
		)
	case:
		format_info_write_empty(pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind)
	}
}

@(export)
gfx_format_info :: proc(
	fmt: u32,
	is_depth: c.bool,
	pixel: ^u32,
	bytes_per_block, host_bytes: ^u32,
	compressed, depth, stencil: ^c.bool,
	convert: ^u8,
	kind: ^u8,
) {
	if pixel == nil ||
	   bytes_per_block == nil ||
	   host_bytes == nil ||
	   compressed == nil ||
	   depth == nil ||
	   stencil == nil ||
	   convert == nil ||
	   kind == nil {
		return
	}
	format_info_impl(fmt, is_depth, pixel, bytes_per_block, host_bytes, compressed, depth, stencil, convert, kind)
}