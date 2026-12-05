package host

import "core:c"
import "core:c/libc"

@(export)
aspect_mode_from_text :: proc(text: cstring, custom: ^f32, out: ^c.int) {
	if out == nil {
		return
	}
	if text == nil || libc.strlen(text) == 0 {
		out^ = 0
		return
	}
	if libc.strcmp(text, "window") == 0 || libc.strcmp(text, "match") == 0 {
		out^ = 1
		return
	}
	if libc.strcmp(text, "16:9") == 0 {
		out^ = 0
		return
	}
	if libc.strcmp(text, "16:10") == 0 {
		out^ = 2
		return
	}
	if libc.strcmp(text, "21:9") == 0 {
		out^ = 3
		return
	}
	if libc.strcmp(text, "32:9") == 0 {
		out^ = 4
		return
	}
	a := f32(0)
	base := cast(uintptr)cast(rawptr)text
	bytes := ([^]u8)(base)
	n := int(libc.strlen(text))
	colon := -1
	for i in 0 ..< n {
		if bytes[i] == ':' {
			colon = i
			break
		}
	}
	if colon >= 0 {
		suffix := cast(cstring)cast(rawptr)(base + uintptr(colon + 1))
		a = f32(libc.atof(text) / libc.atof(suffix))
	} else {
		a = f32(libc.atof(text))
	}
	if !(a > 0.5 && a < 8) {
		out^ = 0
		return
	}
	if custom != nil {
		custom^ = a
	}
	out^ = 5
}

@(export)
aspect_text_from_mode :: proc(mode: c.int, custom: f32, out: [^]u8, n: c.size_t) {
	if out == nil || n == 0 {
		return
	}
	if mode == 5 {
		libc.snprintf(out, n, "%.6g", c.double(custom))
		return
	}
	token := "16:9"
	if mode == 1 {
		token = "window"
	} else if mode == 2 {
		token = "16:10"
	} else if mode == 3 {
		token = "21:9"
	} else if mode == 4 {
		token = "32:9"
	}
	libc.snprintf(out, n, "%s", cast(cstring)raw_data(token))
}
