package host

import "core:c"
import "core:c/libc"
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

DISK_HEADER_BYTES    :: 40
MAX_DISK_FILE_BYTES  :: 128 * 1024 * 1024
MAX_DISK_ENTRIES     :: 65536
MAX_DISK_SOURCE_BYTES :: 4 * 1024 * 1024

MAGIC_INDEXED: [8]u8 : {'W', 'W', 'V', 'K', 'S', 'C', '0', '4'}
MAGIC_RECORDS: [8]u8 : {'W', 'W', 'V', 'K', 'S', 'C', '0', '3'}
MAGIC_LEGACY:  [8]u8 : {'W', 'W', 'V', 'K', 'S', 'C', '0', '2'}

foreign {
	gfx_disk_zlib_unpack :: proc "c" (
		packed: [^]u8,
		packed_len: c.int,
		words: [^]u32,
		word_count: c.int,
	) -> c.int ---
}

@(private = "file")
disk_magic_eq :: proc(data: [^]u8, magic: [8]u8) -> bool {
	for i in 0 ..< 8 {
		if data[i] != magic[i] {
			return false
		}
	}
	return true
}

@(private = "file")
disk_take_checked :: proc(data: [^]u8, data_len: c.int, pos: ^c.int, bytes: c.int) -> (ok: bool, value: u64) {
	if bytes < 0 || bytes > 8 {
		return false, 0
	}
	o := pos^
	if o < 0 || o > data_len || bytes > data_len - o {
		return false, 0
	}
	v := disk_take_body(data, o, bytes)
	pos^ = o + bytes
	return true, v
}

@(private = "file")
disk_words_equal :: proc(a: [^]u32, a_n: c.int, b: [^]u32, b_n: c.int) -> bool {
	if a_n != b_n {
		return false
	}
	for i in 0 ..< a_n {
		if a[i] != b[i] {
			return false
		}
	}
	return true
}

@(private = "file")
disk_find_module :: proc(
	mod_words: [^]u32,
	mod_off: [^]c.int,
	mod_len: [^]c.int,
	mod_n: c.int,
	words: [^]u32,
	word_n: c.int,
) -> c.int {
	for i in 0 ..< mod_n {
		off := mod_off[i]
		n := mod_len[i]
		if disk_words_equal(words, word_n, &mod_words[off], n) {
			return i
		}
	}
	return -1
}

@(private = "file")
disk_key_seen :: proc(keys: [^]u64, n: c.int, key: u64) -> bool {
	for i in 0 ..< n {
		if keys[i] == key {
			return true
		}
	}
	return false
}

@(private = "file")
DiskDecodeScratchModule :: struct {
	words: [^]u32,
	word_count: c.int,
}

@(private = "file")
disk_find_scratch_module :: proc(
	mods: [^]DiskDecodeScratchModule,
	mod_n: c.int,
	words: [^]u32,
	word_n: c.int,
) -> c.int {
	for i in 0 ..< mod_n {
		if disk_words_equal(words, word_n, mods[i].words, mods[i].word_count) {
			return i
		}
	}
	return -1
}

@(private = "file")
DiskDecodeBuild :: struct {
	write: bool,
	scratch_mods: [^]DiskDecodeScratchModule,
	module_n: c.int,
	module_cap: c.int,
	mod_cap: c.int,
	mod_word_off: [^]c.int,
	mod_word_len: [^]c.int,
	mod_words: [^]u32,
	mod_words_cap: c.int,
	mod_words_next: c.int,
	mod_words_total: c.int,
}

@(private = "file")
disk_decode_find :: proc(b: ^DiskDecodeBuild, words: [^]u32, word_n: c.int) -> c.int {
	if b.write && b.mod_words != nil {
		return disk_find_module(b.mod_words, b.mod_word_off, b.mod_word_len, b.module_n, words, word_n)
	}
	return disk_find_scratch_module(b.scratch_mods, b.module_n, words, word_n)
}

@(private = "file")
disk_decode_append :: proc(b: ^DiskDecodeBuild, words: [^]u32, word_n: c.int) -> (mod_idx: c.int, ok: bool) {
	if idx := disk_decode_find(b, words, word_n); idx >= 0 {
		return idx, true
	}
	if b.write && b.mod_words != nil {
		if b.module_n >= b.mod_cap || b.mod_words_next + word_n > b.mod_words_cap {
			return -1, false
		}
		b.mod_word_off[b.module_n] = b.mod_words_next
		b.mod_word_len[b.module_n] = word_n
		for i in 0 ..< word_n {
			b.mod_words[b.mod_words_next + i] = words[i]
		}
		b.mod_words_next += word_n
	} else {
		if b.module_n >= b.module_cap {
			new_cap := b.module_cap == 0 ? 8 : b.module_cap * 2
			new_scr := cast([^]DiskDecodeScratchModule) libc.realloc(b.scratch_mods, c.size_t(new_cap * size_of(DiskDecodeScratchModule)))
			if new_scr == nil {
				return -1, false
			}
			b.scratch_mods = new_scr
			b.module_cap = new_cap
		}
		ptr := cast([^]u32) libc.malloc(c.size_t(word_n * size_of(u32)))
		if ptr == nil {
			return -1, false
		}
		for i in 0 ..< word_n {
			ptr[i] = words[i]
		}
		b.scratch_mods[b.module_n] = DiskDecodeScratchModule{ptr, word_n}
	}
	b.module_n += 1
	b.mod_words_total += word_n
	return b.module_n - 1, true
}

@(private = "file")
disk_decode_run :: proc(
	file: [^]u8,
	file_len: c.int,
	fingerprint: u64,
	write: bool,
	rec_cap: c.int,
	rec_keys: [^]u64,
	rec_vertex: [^]c.bool,
	rec_usage: [^]u32,
	rec_src_low: [^]u64,
	rec_src_high: [^]u64,
	rec_src_len: [^]u32,
	rec_mod_idx: [^]c.int,
	rec_legacy_src_off: [^]c.int,
	mod_cap: c.int,
	mod_word_off: [^]c.int,
	mod_word_len: [^]c.int,
	mod_words: [^]u32,
	mod_words_cap: c.int,
	legacy_src: [^]u8,
	legacy_src_cap: c.int,
	legacy_out: ^bool,
	bytes_out: ^u64,
	rec_count_out: ^c.int,
	mod_count_out: ^c.int,
	mod_words_total_out: ^c.int,
	legacy_src_len_out: ^c.int,
) -> bool {
	if file == nil && file_len > 0 {
		return false
	}
	if file_len < DISK_HEADER_BYTES || file_len > MAX_DISK_FILE_BYTES {
		return false
	}
	is_legacy := disk_magic_eq(file, MAGIC_LEGACY)
	is_records := disk_magic_eq(file, MAGIC_RECORDS)
	is_indexed := disk_magic_eq(file, MAGIC_INDEXED)
	if !is_legacy && !is_records && !is_indexed {
		return false
	}
	legacy_out^ = is_legacy || is_records

	pos: c.int = 8
	ok: bool
	v: u64
	ok, v = disk_take_checked(file, file_len, &pos, 8)
	stored := v
	if !ok || stored != fingerprint {
		return false
	}
	ok, v = disk_take_checked(file, file_len, &pos, 8)
	payload_len := v
	if !ok || payload_len != u64(file_len - DISK_HEADER_BYTES) {
		return false
	}
	ok, v = disk_take_checked(file, file_len, &pos, 8)
	sum := v
	if !ok {
		return false
	}
	body_len := file_len - DISK_HEADER_BYTES
	csum := disk_checksum_body(&file[DISK_HEADER_BYTES], body_len)
	if sum != csum {
		return false
	}
	ok, v = disk_take_checked(file, file_len, &pos, 8)
	count := v
	if !ok || count > MAX_DISK_ENTRIES {
		return false
	}

	scratch_keys: [^]u64 = nil
	record_n: c.int = 0
	legacy_src_len: c.int = 0
	bytes: u64 = DISK_HEADER_BYTES
	build := DiskDecodeBuild{
		write = write,
		mod_cap = mod_cap,
		mod_word_off = mod_word_off,
		mod_word_len = mod_word_len,
		mod_words = mod_words,
		mod_words_cap = mod_words_cap,
	}

	defer {
		if build.scratch_mods != nil {
			for i in 0 ..< build.module_n {
				libc.free(build.scratch_mods[i].words)
			}
			libc.free(build.scratch_mods)
		}
		if scratch_keys != nil {
			libc.free(scratch_keys)
		}
	}

	if is_indexed {
		ok, v = disk_take_checked(file, file_len, &pos, 8)
		module_count := v
		if !ok || module_count > MAX_DISK_ENTRIES {
			return false
		}
		bytes += 8
		for i in 0 ..< c.int(module_count) {
			ok, v = disk_take_checked(file, file_len, &pos, 4)
			word_count := v
			ok2, v2 := disk_take_checked(file, file_len, &pos, 4)
			packed := v2
			if !ok || !ok2 || word_count < 5 || word_count > MAX_SPIRV_WORDS || packed == 0 ||
			   packed > u64(file_len - pos) {
				return false
			}
			padded := (c.int(packed) + 3) & ~c.int(3)
			if padded > file_len - pos {
				return false
			}
			code := cast([^]u32) libc.malloc(c.size_t(word_count * size_of(u32)))
			if code == nil {
				return false
			}
			unpacked := gfx_disk_zlib_unpack(&file[pos], c.int(packed), code, c.int(word_count)) == 1 &&
				disk_spirv_valid_body(code, c.int(word_count))
			added := false
			if unpacked {
				pos += padded
				_, added = disk_decode_append(&build, code, c.int(word_count))
			}
			libc.free(code)
			if !unpacked || !added {
				return false
			}
			bytes += word_count * 4
			if bytes > MAX_DISK_FILE_BYTES {
				return false
			}
		}
	}

	if count > 0 {
		scratch_keys = cast([^]u64) libc.malloc(c.size_t(c.int(count) * size_of(u64)))
		if scratch_keys == nil {
			return false
		}
	}

	for i in 0 ..< c.int(count) {
		ok, v = disk_take_checked(file, file_len, &pos, 8)
		key := v
		if !ok {
			return false
		}
		if disk_key_seen(scratch_keys, record_n, key) {
			return false
		}
		scratch_keys[record_n] = key

		ok, v = disk_take_checked(file, file_len, &pos, 4)
		stage := v
		ok2, v2 := disk_take_checked(file, file_len, &pos, 4)
		source_length := v2
		if !ok || !ok2 || stage > 1 || source_length == 0 || source_length > MAX_DISK_SOURCE_BYTES {
			return false
		}
		low: u64 = 0
		high: u64 = 0
		usage: u32 = 0
		if !is_legacy {
			ok, v = disk_take_checked(file, file_len, &pos, 8)
			low = v
			ok2, v2 = disk_take_checked(file, file_len, &pos, 8)
			high = v2
			ok3, v3 := disk_take_checked(file, file_len, &pos, 4)
			usage = u32(v3)
			if !ok || !ok2 || !ok3 {
				return false
			}
		}

		mod_idx: c.int = 0
		legacy_off: c.int = -1

		if is_indexed {
			ok, v = disk_take_checked(file, file_len, &pos, 4)
			index := c.int(v)
			if !ok || index < 0 || index >= build.module_n {
				return false
			}
			mod_idx = index
			bytes += RECORD_HEADER_BYTES
		} else {
			ok, v = disk_take_checked(file, file_len, &pos, 4)
			word_count := v
			if !ok || word_count < 5 || word_count > MAX_SPIRV_WORDS {
				return false
			}
			if is_legacy {
				if c.int(source_length) > file_len - pos {
					return false
				}
				legacy_off = legacy_src_len
				if write && legacy_src != nil {
					if legacy_src_len + c.int(source_length) > legacy_src_cap {
						return false
					}
					for j in 0 ..< c.int(source_length) {
						legacy_src[legacy_src_len + j] = file[pos + j]
					}
				}
				pos += c.int(source_length)
				legacy_src_len += c.int(source_length)
				low = 0
				high = 0
			}
			if c.int(word_count) > (file_len - pos) / 4 {
				return false
			}
			code := cast([^]u32) libc.malloc(c.size_t(word_count * size_of(u32)))
			if code == nil {
				return false
			}
			copied := true
			for j in 0 ..< c.int(word_count) {
				tok, w := disk_take_checked(file, file_len, &pos, 4)
				if !tok {
					copied = false
					break
				}
				code[j] = u32(w)
			}
			valid := copied && disk_spirv_valid_body(code, c.int(word_count))
			found: c.int = -1
			added := true
			if valid {
				found = disk_decode_find(&build, code, c.int(word_count))
				if found < 0 {
					mod_idx, added = disk_decode_append(&build, code, c.int(word_count))
				} else {
					mod_idx = found
				}
			}
			libc.free(code)
			if !valid || !added {
				return false
			}
			bytes += disk_record_bytes_body(word_count, found < 0)
		}

		if write {
			rec_keys[record_n] = key
			rec_vertex[record_n] = stage != 0
			rec_usage[record_n] = usage
			rec_src_low[record_n] = low
			rec_src_high[record_n] = high
			rec_src_len[record_n] = u32(source_length)
			rec_mod_idx[record_n] = mod_idx
			rec_legacy_src_off[record_n] = legacy_off
		}
		record_n += 1
	}

	if pos != file_len {
		return false
	}

	bytes_out^ = bytes
	rec_count_out^ = record_n
	mod_count_out^ = build.module_n
	mod_words_total_out^ = build.mod_words_total
	legacy_src_len_out^ = legacy_src_len
	return true
}

@(export)
gfx_disk_decode :: proc(
	file: [^]u8,
	file_len: c.int,
	fingerprint: u64,
	ok: ^c.bool,
	legacy: ^c.bool,
	bytes_out: ^u64,
	rec_count: ^c.int,
	rec_cap: c.int,
	rec_keys: [^]u64,
	rec_vertex: [^]c.bool,
	rec_usage: [^]u32,
	rec_src_low: [^]u64,
	rec_src_high: [^]u64,
	rec_src_len: [^]u32,
	rec_mod_idx: [^]c.int,
	rec_legacy_src_off: [^]c.int,
	mod_count: ^c.int,
	mod_cap: c.int,
	mod_word_off: [^]c.int,
	mod_word_len: [^]c.int,
	mod_words: [^]u32,
	mod_words_cap: c.int,
	mod_words_total: ^c.int,
	legacy_src: [^]u8,
	legacy_src_cap: c.int,
	legacy_src_len: ^c.int,
) {
	if ok == nil do return
	ok^ = false
	if legacy == nil || bytes_out == nil || rec_count == nil || mod_count == nil ||
	   mod_words_total == nil || legacy_src_len == nil {
		return
	}
	write := rec_keys != nil
	if write {
		if rec_cap < 0 || mod_cap < 0 || mod_words_cap < 0 || legacy_src_cap < 0 {
			return
		}
	}

	legacy_flag: bool = false
	need_recs: c.int = 0
	need_mods: c.int = 0
	need_words: c.int = 0
	need_legacy: c.int = 0
	accounted: u64 = 0

	parsed := disk_decode_run(
		file,
		file_len,
		fingerprint,
		false,
		0,
		nil,
		nil,
		nil,
		nil,
		nil,
		nil,
		nil,
		nil,
		0,
		nil,
		nil,
		nil,
		0,
		nil,
		0,
		&legacy_flag,
		&accounted,
		&need_recs,
		&need_mods,
		&need_words,
		&need_legacy,
	)
	if !parsed {
		return
	}

	rec_count^ = need_recs
	mod_count^ = need_mods
	mod_words_total^ = need_words
	legacy_src_len^ = need_legacy
	legacy^ = legacy_flag
	bytes_out^ = accounted

	if !write {
		ok^ = true
		return
	}

	if rec_cap < need_recs || mod_cap < need_mods || mod_words_cap < need_words ||
	   legacy_src_cap < need_legacy ||
	   (need_recs > 0 &&
	    (rec_vertex == nil ||
	     rec_usage == nil ||
	     rec_src_low == nil ||
	     rec_src_high == nil ||
	     rec_src_len == nil ||
	     rec_mod_idx == nil ||
	     rec_legacy_src_off == nil)) ||
	   (need_mods > 0 && (mod_word_off == nil || mod_word_len == nil)) ||
	   (need_legacy > 0 && legacy_src == nil) {
		return
	}

	parsed = disk_decode_run(
		file,
		file_len,
		fingerprint,
		true,
		rec_cap,
		rec_keys,
		rec_vertex,
		rec_usage,
		rec_src_low,
		rec_src_high,
		rec_src_len,
		rec_mod_idx,
		rec_legacy_src_off,
		mod_cap,
		mod_word_off,
		mod_word_len,
		mod_words,
		mod_words_cap,
		legacy_src,
		legacy_src_cap,
		&legacy_flag,
		&accounted,
		&need_recs,
		&need_mods,
		&need_words,
		&need_legacy,
	)
	if !parsed {
		return
	}
	ok^ = true
}