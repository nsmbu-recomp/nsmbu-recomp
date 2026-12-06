package host

import "core:c"
import "core:c/libc"

SAVE_SIZE :: 0xB134
SAVE_SLOT :: 0x204
SAVE_MAIN :: 0x10
SAVE_QUICK :: 0xC28

save_copy :: proc(out: [^]u8, cap: int, head, extra: [^]u8) -> bool {
	hn := int(libc.strlen(cast(cstring)cast(rawptr)head))
	en := int(libc.strlen(cast(cstring)cast(rawptr)extra))
	if hn < 0 || en < 0 || hn + en + 1 > cap {
		return false
	}
	libc.memcpy(out, head, c.size_t(hn))
	dst := cast([^]u8)(cast(uintptr)cast(rawptr)out + uintptr(hn))
	libc.memcpy(dst, extra, c.size_t(en))
	dst[en] = 0
	return true
}

@(export)
save_play_time :: proc(seconds: c.uint, out: [^]u8, out_cap: c.int, out_n, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if out_n != nil {
		out_n^ = 0
	}
	if fail == nil || out_n == nil || out == nil || out_cap < 32 {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	save_time(seconds, out)
	n := int(libc.strlen(cast(cstring)cast(rawptr)out))
	if n < 0 || n >= int(out_cap) {
		fail^ = 1
		return
	}
	out_n^ = c.int(n)
}

save_time :: proc(seconds: c.uint, buf: [^]u8) {
	if seconds >= 3600 {
		libc.snprintf(buf, 32, "%uh %um", seconds / 3600, (seconds % 3600) / 60)
		return
	}
	if seconds >= 60 {
		libc.snprintf(buf, 32, "%um %us", seconds / 60, seconds % 60)
		return
	}
	libc.snprintf(buf, 32, "%us", seconds)
}

save_be32 :: proc(data: [^]u8, at: int) -> u32 {
	b0 := u32(data[at])
	b1 := u32(data[at + 1])
	b2 := u32(data[at + 2])
	b3 := u32(data[at + 3])
	return b0 << 24 | b1 << 16 | b2 << 8 | b3
}

save_view :: proc(data: [^]u8, rec: int, out: [^]u32) {
	if data[rec] == 0 {
		return
	}
	out[7] = 1
	out[10] = u32(data[rec + 2])
	out[11] = u32(data[rec + 4])
	out[12] = u32(data[rec + 5])
	out[13] = u32(data[rec + 6])
	lives := u32(data[rec + 0x0C])
	if lives == 0 {
		lives = 5
	}
	out[9] = lives
	out[15] = save_be32(data, rec + 0x30)
	courses: u32 = 0
	for i in 0 ..< 123 {
		if data[rec + 0x6B + i] != 0 {
			courses += 1
		}
	}
	out[14] = courses
}

@(export)
save_inspect_bytes :: proc(data: [^]u8, size: c.size_t, out: [^]u32) {
	if out == nil {
		return
	}
	for i in 0 ..< 16 {
		out[i] = 0
	}
	n := int(size)
	if data == nil || n < SAVE_SIZE {
		return
	}
	out[0] = 1
	if data[0] != 'R' || data[1] != 'P' || data[2] != 'S' || data[3] != 'D' {
		return
	}
	out[1] = 1
	out[2] = u32(data[4])
	out[3] = u32(data[5])
	out[4] = u32(data[6])
	last := u32(data[7])
	if last > 5 {
		last = 5
	}
	out[5] = last
	used: u32 = 0
	for i in 0 ..< 3 {
		if data[SAVE_MAIN + i * SAVE_SLOT] != 0 {
			used += 1
		}
	}
	out[6] = used
	file := int(last)
	quick := SAVE_QUICK + file * SAVE_SLOT
	main := SAVE_MAIN + file * SAVE_SLOT
	if data[quick] != 0 {
		save_view(data, quick, out)
		out[8] = 1
		return
	}
	save_view(data, main, out)
}

@(export)
save_summary :: proc(present, readable: c.int, v0, v1, v2, last_file: c.uint8_t, used_files: c.int, used: c.int, lives, coins, world: c.uint8_t, courses: c.int, play_seconds: c.uint32_t, out: [^]u8, cap: c.size_t, mode: ^c.int) {
	if mode == nil {
		return
	}
	mode^ = 2
	if out == nil || cap < 2 {
		return
	}
	if present == 0 {
		text := "No game save yet."
		libc.snprintf(out, cap, "%s", cast(cstring)raw_data(text))
		mode^ = 1
		return
	}
	if readable == 0 {
		text := "Game save could not be read."
		libc.snprintf(out, cap, "%s", cast(cstring)raw_data(text))
		mode^ = 1
		return
	}
	head: [96]u8
	plural := cast(cstring)""
	if used_files != 1 {
		plural = "s"
	}
	libc.snprintf(
		cast([^]u8)&head[0],
		96,
		"%d file%s \u00b7 last file %u \u00b7 save %u.%u.%u",
		used_files,
		plural,
		c.uint(last_file) + 1,
		c.uint(v0),
		c.uint(v1),
		c.uint(v2),
	)
	if used == 0 {
		tail := " \u00b7 empty"
		if !save_copy(out, int(cap), cast([^]u8)&head[0], cast([^]u8)raw_data(tail)) {
			return
		}
		mode^ = 1
		return
	}
	clock: [32]u8
	save_time(c.uint(play_seconds), cast([^]u8)&clock[0])
	body: [160]u8
	libc.snprintf(
		cast([^]u8)&body[0],
		160,
		" \u00b7 World %u \u00b7 %u lives \u00b7 %u coins \u00b7 %d courses \u00b7 %s",
		c.uint(world) + 1,
		c.uint(lives),
		c.uint(coins),
		courses,
		cast(cstring)cast(rawptr)&clock[0],
	)
	if !save_copy(out, int(cap), cast([^]u8)&head[0], cast([^]u8)&body[0]) {
		return
	}
	mode^ = 1
}
