package host

import "core:c"

Fact :: struct {
	redrawn: c.bool,
	regular: c.bool,
	read_back: c.bool,
	peeked:   c.bool,
	copied:   c.bool,
}

fact_verdict :: proc(t: Fact) -> c.uint8_t {
	if t.read_back == true || t.peeked == true {
		return 3
	}
	if t.copied == true {
		return 4
	}
	if t.redrawn != true && t.regular != true {
		return 2
	}
	return 0
}

@(export)
bg_classify :: proc(level: c.uint8_t, colors: [^]Fact, color_count: c.int, depth: ^Fact, out: ^c.uint8_t) {
	if out == nil {
		return
	}
	if level != 1 {
		out^ = 1
		return
	}
	if colors != nil {
		for i in 0 ..< int(color_count) {
			v := fact_verdict(colors[i])
			if v != 0 {
				out^ = v
				return
			}
		}
	}
	if depth != nil {
		v := fact_verdict(depth^)
		if v != 0 {
			out^ = v
			return
		}
	}
	out^ = 0
}

@(export)
bg_parse_level :: proc(text: cstring, out: ^c.uint8_t) {
	if out == nil {
		return
	}
	if text != nil {
		bytes := ([^]u8)(cast(uintptr)cast(rawptr)text)
		if bytes[0] == 'f' && bytes[1] == 'a' && bytes[2] == 's' && bytes[3] == 't' && bytes[4] == 0 {
			out^ = 1
			return
		}
	}
	out^ = 0
}

@(export)
bg_verdict_name :: proc(verdict: c.uint8_t, out: ^cstring) {
	if out == nil {
		return
	}
	names := [?]string{
		"left out",
		"option off",
		"new or one-off target",
		"read back",
		"copied",
	}
	if int(verdict) >= len(names) {
		out^ = "?"
		return
	}
	out^ = cast(cstring)raw_data(names[int(verdict)])
}

@(export)
bg_level_name :: proc(level: c.uint8_t, out: ^cstring) {
	if out == nil {
		return
	}
	if level == 1 {
		text := "fast"
		out^ = cast(cstring)raw_data(text)
		return
	}
	text := "off"
	out^ = cast(cstring)raw_data(text)
}

@(export)
bg_level_value :: proc(level: c.uint8_t, out: ^cstring) {
	if out == nil {
		return
	}
	if level == 1 {
		text := "fast"
		out^ = cast(cstring)raw_data(text)
		return
	}
	text := "0"
	out^ = cast(cstring)raw_data(text)
}

@(export)
bg_must_wait :: proc(valid, first_frame: c.bool, last_frame, frame: c.uint64_t, out: ^c.int) {
	if out == nil {
		return
	}
	on := true
	if valid == true {
		if frame == last_frame {
			on = first_frame == true
		} else {
			on = frame < last_frame || frame - last_frame != 1
		}
	}
	out^ = 1 if on else 0
}
