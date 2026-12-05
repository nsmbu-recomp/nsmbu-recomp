package host

import "core:c"

@(export)
env_expand_path :: proc(path: cstring, home: cstring, out: [^]u8, cap: c.size_t, mode: ^c.int) {
	if mode == nil {
		return
	}
	if path == nil {
		mode^ = 0
		return
	}
	text := ([^]u8)(cast(uintptr)cast(rawptr)path)
	if text[0] == 0 || text[0] != '~' || (text[1] != 0 && text[1] != '/') {
		mode^ = 0
		return
	}
	if out == nil || cap < 2 {
		mode^ = 2
		return
	}
	n := 0
	if home != nil {
		src := ([^]u8)(cast(uintptr)cast(rawptr)home)
		for src[n] != 0 {
			if c.size_t(n + 1) >= cap {
				mode^ = 2
				return
			}
			out[n] = src[n]
			n += 1
		}
	}
	if text[1] == '/' {
		i := 1
		for text[i] != 0 {
			if c.size_t(n + 1) >= cap {
				mode^ = 2
				return
			}
			out[n] = text[i]
			n += 1
			i += 1
		}
	}
	out[n] = 0
	mode^ = 1
}
