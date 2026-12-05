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
