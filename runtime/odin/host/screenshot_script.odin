package host

import "core:c"
import "core:c/libc"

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
