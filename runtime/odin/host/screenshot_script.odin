package host

import "core:c"
import "core:c/libc"

foreign import zlib "system:z"

foreign zlib {
	compress2     :: proc(dest: rawptr, destLen: ^c.ulong, source: rawptr, sourceLen: c.ulong, level: c.int) -> c.int ---
	compressBound :: proc(sourceLen: c.ulong) -> c.ulong ---
	crc32         :: proc(crc: c.ulong, buf: rawptr, len: c.uint) -> c.ulong ---
}

@(export)
screenshot_scripted :: proc(text: cstring, out: [^]u64, count, overflow: ^c.int) {
	if count != nil {
		count^ = 0
	}
	if overflow != nil {
		overflow^ = 0
	}
	if count == nil || overflow == nil || out == nil {
		if overflow != nil {
			overflow^ = 1
		}
		return
	}
	if text == nil {
		return
	}
	raw := ([^]u8)(cast(uintptr)cast(rawptr)text)
	i := 0
	for raw[i] != 0 {
		end: [^]c.char
		value := libc.strtoull(cstring(&raw[i]), &end, 10)
		if cast(uintptr)end == cast(uintptr)&raw[i] {
			break
		}
		if count^ >= 64 {
			overflow^ = 1
			return
		}
		out[count^] = value
		count^ += 1
		i = int(cast(uintptr)end - cast(uintptr)&raw[0])
		for raw[i] == ',' {
			i += 1
		}
	}
}

@(export)
screenshot_key_down :: proc(code, first, second: c.int, out: ^c.int) {
	if out == nil {
		return
	}
	hit := code >= 0 && code <= 255 && (code == first || code == second)
	out^ = 1 if hit else 0
}

@(export)
screenshot_poll :: proc(have: c.int, sample: f32, now: ^c.int) {
	if now == nil {
		return
	}
	down := have != 0 && sample > 0.5
	now^ = 1 if down else 0
}

png_abs :: proc(v: int) -> int {
	if v < 0 {
		return -v
	}
	return v
}

png_put_u32 :: proc(dst: [^]u8, at: int, value: u32) -> int {
	dst[at] = u8(value >> 24)
	dst[at + 1] = u8(value >> 16)
	dst[at + 2] = u8(value >> 8)
	dst[at + 3] = u8(value)
	return at + 4
}

png_chunk :: proc(dst: [^]u8, at: int, kind: string, data: [^]u8, n: int) -> int {
	pos := png_put_u32(dst, at, u32(n))
	kind_raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(kind))
	for i in 0 ..< 4 {
		dst[pos + i] = kind_raw[i]
	}
	if n > 0 {
		for i in 0 ..< n {
			dst[pos + 4 + i] = data[i]
		}
	}
	sum := crc32(0, nil, 0)
	sum = crc32(sum, rawptr(uintptr(dst) + uintptr(pos)), 4)
	if n > 0 {
		sum = crc32(sum, rawptr(uintptr(dst) + uintptr(pos + 4)), c.uint(n))
	}
	return png_put_u32(dst, pos + 4 + n, u32(sum))
}

@(export)
screenshot_png_bytes :: proc(width, height, stride: c.int, rgba: [^]u8, bgra: c.int, out_ptr: ^rawptr, out_n, overflow: ^c.int) {
	if out_ptr != nil {
		out_ptr^ = nil
	}
	if out_n != nil {
		out_n^ = 0
	}
	if overflow != nil {
		overflow^ = 0
	}
	if out_ptr == nil || out_n == nil || overflow == nil {
		if overflow != nil {
			overflow^ = 1
		}
		return
	}
	if width <= 0 || height <= 0 || rgba == nil || stride < width * 4 {
		return
	}
	row := int(width) * 3
	filtered_n := (row + 1) * int(height)
	if width > 4096 || height > 4096 || stride > 1 << 20 || row + 1 > 262144 || filtered_n > 262144 {
		overflow^ = 1
		return
	}
	filtered := ([^]u8)(libc.malloc(c.size_t(filtered_n)))
	prev := ([^]u8)(libc.malloc(c.size_t(row)))
	cur := ([^]u8)(libc.malloc(c.size_t(row)))
	cand := ([^]u8)(libc.malloc(c.size_t(row)))
	best_bytes := ([^]u8)(libc.malloc(c.size_t(row)))
	defer if filtered != nil {
		libc.free(filtered)
	}
	defer if prev != nil {
		libc.free(prev)
	}
	defer if cur != nil {
		libc.free(cur)
	}
	defer if cand != nil {
		libc.free(cand)
	}
	defer if best_bytes != nil {
		libc.free(best_bytes)
	}
	if filtered == nil || prev == nil || cur == nil || cand == nil || best_bytes == nil {
		overflow^ = 1
		return
	}
	for i in 0 ..< row {
		prev[i] = 0
	}
	for y in 0 ..< int(height) {
		src := y * int(stride)
		if bgra != 0 {
			for x in 0 ..< int(width) {
				cur[x * 3] = rgba[src + x * 4 + 2]
				cur[x * 3 + 1] = rgba[src + x * 4 + 1]
				cur[x * 3 + 2] = rgba[src + x * 4]
			}
		} else {
			for x in 0 ..< int(width) {
				cur[x * 3] = rgba[src + x * 4]
				cur[x * 3 + 1] = rgba[src + x * 4 + 1]
				cur[x * 3 + 2] = rgba[src + x * 4 + 2]
			}
		}
		best_sum: u64 = 0xFFFFFFFFFFFFFFFF
		best_f := 0
		for f in 0 ..< 5 {
			sum: u64 = 0
			for i in 0 ..< row {
				a := 0
				c := 0
				if i >= 3 {
					a = int(cur[i - 3])
					c = int(prev[i - 3])
				}
				b := int(prev[i])
				v := int(cur[i])
				pr := 0
				if f == 1 {
					pr = a
				} else if f == 2 {
					pr = b
				} else if f == 3 {
					pr = (a + b) / 2
				} else if f == 4 {
					p := a + b - c
					pa := png_abs(p - a)
					pb := png_abs(p - b)
					pc := png_abs(p - c)
					pr = c
					if pa <= pb && pa <= pc {
						pr = a
					} else if pb <= pc {
						pr = b
					}
				}
				diff := v - pr
				r := u8(u32(diff))
				cand[i] = r
				if r < 128 {
					sum += u64(r)
				} else {
					sum += 256 - u64(r)
				}
			}
			if sum < best_sum {
				best_sum = sum
				best_f = f
				for i in 0 ..< row {
					best_bytes[i] = cand[i]
				}
			}
		}
		at := y * (row + 1)
		filtered[at] = u8(best_f)
		for i in 0 ..< row {
			filtered[at + 1 + i] = best_bytes[i]
		}
		tmp := prev
		prev = cur
		cur = tmp
	}
	bound := compressBound(c.ulong(filtered_n))
	zbuf := ([^]u8)(libc.malloc(c.size_t(bound)))
	defer if zbuf != nil {
		libc.free(zbuf)
	}
	if zbuf == nil {
		overflow^ = 1
		return
	}
	zn: c.ulong = bound
	if compress2(zbuf, &zn, filtered, c.ulong(filtered_n), 4) != 0 {
		return
	}
	file_n := 70 + int(zn)
	file := ([^]u8)(libc.malloc(c.size_t(file_n)))
	if file == nil {
		overflow^ = 1
		return
	}
	sig := [8]u8{137, 80, 78, 71, 13, 10, 26, 10}
	for i in 0 ..< 8 {
		file[i] = sig[i]
	}
	ihdr: [13]u8
	png_put_u32(&ihdr[0], 0, u32(width))
	png_put_u32(&ihdr[0], 4, u32(height))
	ihdr[8] = 8
	ihdr[9] = 2
	ihdr[10] = 0
	ihdr[11] = 0
	ihdr[12] = 0
	at := png_chunk(file, 8, "IHDR", &ihdr[0], 13)
	srgb := [1]u8{0}
	at = png_chunk(file, at, "sRGB", &srgb[0], 1)
	at = png_chunk(file, at, "IDAT", zbuf, int(zn))
	at = png_chunk(file, at, "IEND", nil, 0)
	if at != file_n {
		libc.free(file)
		overflow^ = 1
		return
	}
	out_ptr^ = file
	out_n^ = c.int(file_n)
}
