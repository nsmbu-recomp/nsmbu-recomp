package host

import "core:c"
import "core:c/libc"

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
