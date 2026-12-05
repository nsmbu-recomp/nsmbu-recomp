package host

import "core:c"
import "core:c/libc"

@(export)
window_game_label :: proc(name: cstring, version: c.int, out: [^]u8, cap: c.size_t) {
	if out == nil || cap <= 1 || name == nil || libc.strlen(name) == 0 {
		if out != nil && cap > 0 {
			out[0] = 0
		}
		return
	}
	v0 := libc.strstr(name, "_V0")
	if v0 != nil {
		at := ([^]u8)(cast(uintptr)cast(rawptr)v0)
		if at[3] == 0 {
			n := int(cast(uintptr)cast(rawptr)v0 - cast(uintptr)cast(rawptr)name)
			libc.snprintf(out, cap, "%.*s v0", c.int(n), name)
			return
		}
	}
	if libc.strncmp(name, "NSMBU_NSLU_", 11) == 0 {
		rest := cast(cstring)cast(rawptr)(cast(uintptr)cast(rawptr)name + 11)
		libc.snprintf(out, cap, "NSMBU+NSLU %s v%d", rest, version)
		return
	}
	libc.snprintf(out, cap, "%s v%d", name, version)
}

release_label :: proc(out: [^]u8, cap: c.size_t, version: cstring) {
	if out == nil || cap <= 1 || version == nil || libc.strlen(version) == 0 {
		if out != nil && cap > 0 {
			out[0] = 0
		}
		return
	}
	if libc.strncmp(version, "dev", 3) == 0 {
		libc.snprintf(out, cap, "dev git")
		return
	}
	plus := libc.strchr(version, '+')
	if plus != nil {
		n := int(cast(uintptr)cast(rawptr)plus - cast(uintptr)cast(rawptr)version)
		base := version
		if n > 0 {
			first := ([^]u8)(cast(uintptr)cast(rawptr)version)
			if first[0] == 'v' {
				base = cast(cstring)cast(rawptr)(cast(uintptr)cast(rawptr)version + 1)
				n -= 1
			}
		}
		libc.snprintf(out, cap, "%.*s git", c.int(n), base)
		return
	}
	libc.snprintf(out, cap, "%s", version)
}

@(export)
window_format_base :: proc(version: cstring, app: cstring, game_name: cstring, game_version: c.int, out: [^]u8, cap: c.size_t) {
	if out == nil || cap == 0 {
		return
	}
	release: [48]u8
	game: [48]u8
	release_label(&release[0], 48, version)
	window_game_label(game_name, game_version, &game[0], 48)
	libc.snprintf(out, cap, "%s - %s - %s", app, cast(cstring)cast(rawptr)&release[0], cast(cstring)cast(rawptr)&game[0])
}
