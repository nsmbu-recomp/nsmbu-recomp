package host

import "core:c"

@(private="file")
ACTION_IDS: [26]string = {
	"A", "B", "X", "Y", "L", "R", "ZL", "ZR",
	"Plus", "Minus", "Home",
	"DpadUp", "DpadDown", "DpadLeft", "DpadRight",
	"LeftStickClick", "RightStickClick",
	"LeftStickUp", "LeftStickDown", "LeftStickLeft", "LeftStickRight",
	"RightStickUp", "RightStickDown", "RightStickLeft", "RightStickRight",
	"Screenshot",
}

@(private="file")
ACTION_BITS: [26]u32 = {
	0x8000, 0x4000, 0x2000, 0x1000,
	0x0020, 0x0010, 0x0080, 0x0040,
	0x0008, 0x0004, 0x0002,
	0x0200, 0x0100, 0x0800, 0x0400,
	0x00040000, 0x00020000,
	0, 0, 0, 0, 0, 0, 0, 0, 0,
}

@(export)
input_map_action_bit :: proc(a: c.int) -> u32 {
	if a < 0 || a >= len(ACTION_BITS) {
		return 0
	}
	return ACTION_BITS[a]
}

@(export)
input_map_action_id :: proc(a: c.int) -> cstring {
	if a < 0 || a >= len(ACTION_IDS) {
		return ""
	}
	return cstring(raw_data(ACTION_IDS[a]))
}

@(private="file")
PAD_IDS: [26]string = {
	"",
	"A", "B", "X", "Y",
	"LeftShoulder", "RightShoulder", "LeftTrigger", "RightTrigger",
	"Menu", "Options", "Home",
	"LeftStickButton", "RightStickButton",
	"DpadUp", "DpadDown", "DpadLeft", "DpadRight",
	"LeftStickUp", "LeftStickDown", "LeftStickLeft", "LeftStickRight",
	"RightStickUp", "RightStickDown", "RightStickLeft", "RightStickRight",
}

@(export)
input_map_pad_id :: proc(p: c.int) -> cstring {
	if p < 0 || p >= len(PAD_IDS) || len(PAD_IDS[p]) == 0 {
		return ""
	}
	return cstring(raw_data(PAD_IDS[p]))
}

@(export)
input_map_pad_from_id :: proc(id: cstring) -> c.int {
	if id == nil {
		return 0
	}
	id_str := string(id)
	if len(id_str) == 0 {
		return 0
	}
	for i in 1 ..< len(PAD_IDS) {
		if id_str == PAD_IDS[i] {
			return c.int(i)
		}
	}
	return -1
}

@(export)
input_map_action_from_id :: proc(id: cstring) -> c.int {
	if id == nil {
		return -1
	}
	id_str := string(id)
	for i in 0 ..< len(ACTION_IDS) {
		if id_str == ACTION_IDS[i] {
			return c.int(i)
		}
	}
	return -1
}

@(private="file")
Key_Entry :: struct {
	code: i32,
	id:   string,
}

// Matches kKeys in runtime/src/input/input_map.cpp (code, id) order.
@(private="file")
KEYS: [103]Key_Entry = {
	{0x00, "A"}, {0x0B, "B"}, {0x08, "C"}, {0x02, "D"},
	{0x0E, "E"}, {0x03, "F"}, {0x05, "G"}, {0x04, "H"},
	{0x22, "I"}, {0x26, "J"}, {0x28, "K"}, {0x25, "L"},
	{0x2E, "M"}, {0x2D, "N"}, {0x1F, "O"}, {0x23, "P"},
	{0x0C, "Q"}, {0x0F, "R"}, {0x01, "S"}, {0x11, "T"},
	{0x20, "U"}, {0x09, "V"}, {0x0D, "W"}, {0x07, "X"},
	{0x10, "Y"}, {0x06, "Z"},
	{0x1D, "0"}, {0x12, "1"}, {0x13, "2"}, {0x14, "3"},
	{0x15, "4"}, {0x17, "5"}, {0x16, "6"}, {0x1A, "7"},
	{0x1C, "8"}, {0x19, "9"},
	{0x1B, "Minus"}, {0x18, "Equal"}, {0x21, "LeftBracket"}, {0x1E, "RightBracket"},
	{0x2A, "Backslash"}, {0x29, "Semicolon"}, {0x27, "Quote"}, {0x2B, "Comma"},
	{0x2F, "Period"}, {0x2C, "Slash"}, {0x32, "Grave"},
	{0x0A, "Section"},
	{0x31, "Space"}, {0x24, "Return"}, {0x30, "Tab"},
	{0x33, "Backspace"}, {0x75, "ForwardDelete"},
	{0x35, "Escape"},
	{0x38, "LeftShift"}, {0x3C, "RightShift"},
	{0x3B, "LeftControl"}, {0x3E, "RightControl"},
	{0x3A, "LeftOption"}, {0x3D, "RightOption"},
	{0x39, "CapsLock"},
	{0x7E, "Up"}, {0x7D, "Down"}, {0x7B, "Left"}, {0x7C, "Right"},
	{0x73, "HomeKey"}, {0x77, "End"}, {0x74, "PageUp"}, {0x79, "PageDown"},
	{0x7A, "F1"}, {0x78, "F2"}, {0x63, "F3"}, {0x76, "F4"},
	{0x60, "F5"}, {0x61, "F6"}, {0x62, "F7"}, {0x64, "F8"},
	{0x65, "F9"}, {0x6D, "F10"}, {0x67, "F11"}, {0x6F, "F12"},
	{0x69, "F13"}, {0x6B, "F14"}, {0x71, "F15"}, {0x6A, "F16"},
	{0x52, "Keypad0"}, {0x53, "Keypad1"}, {0x54, "Keypad2"}, {0x55, "Keypad3"},
	{0x56, "Keypad4"}, {0x57, "Keypad5"}, {0x58, "Keypad6"}, {0x59, "Keypad7"},
	{0x5B, "Keypad8"}, {0x5C, "Keypad9"},
	{0x41, "KeypadDecimal"}, {0x43, "KeypadMultiply"}, {0x45, "KeypadPlus"},
	{0x4E, "KeypadMinus"}, {0x4B, "KeypadDivide"}, {0x4C, "KeypadEnter"},
	{0x51, "KeypadEquals"}, {0x47, "KeypadClear"},
}

@(private="file")
write_cstring :: proc(src: string, out: [^]u8, cap: c.int) {
	if out == nil || cap < 1 {
		return
	}
	limit := int(cap - 1)
	if limit <= 0 {
		out[0] = 0
		return
	}
	n := min(len(src), limit)
	for i in 0 ..< n {
		out[i] = src[i]
	}
	out[n] = 0
}

@(private="file")
write_key_fallback :: proc(code: i32, out: [^]u8, cap: c.int) {
	if out == nil || cap < 1 {
		return
	}
	prefix := "Key"
	pos := 0
	for i in 0 ..< len(prefix) {
		if pos >= int(cap) - 1 {
			out[pos] = 0
			return
		}
		out[pos] = prefix[i]
		pos += 1
	}
	tmp: [4]u8
	digit_count := 0
	v := code
	if v == 0 {
		tmp[0] = '0'
		digit_count = 1
	} else {
		for v > 0 {
			tmp[digit_count] = u8('0' + (v % 10))
			digit_count += 1
			v /= 10
		}
		for i in 0 ..< digit_count / 2 {
			tmp[i], tmp[digit_count - 1 - i] = tmp[digit_count - 1 - i], tmp[i]
		}
	}
	for i in 0 ..< digit_count {
		if pos >= int(cap) - 1 {
			out[pos] = 0
			return
		}
		out[pos] = tmp[i]
		pos += 1
	}
	out[pos] = 0
}

@(export)
input_map_key_id :: proc(code: c.int, out: [^]u8, cap: c.int) {
	if out == nil || cap < 1 {
		return
	}
	c := i32(code)
	if c < 0 || c > 255 {
		out[0] = 0
		return
	}
	for k in KEYS {
		if k.code == c {
			write_cstring(k.id, out, cap)
			return
		}
	}
	write_key_fallback(c, out, cap)
}

@(private="file")
parse_key_numeric_suffix :: proc(s: string) -> (value: int, ok: bool) {
	i := 0
	for i < len(s) && (s[i] == ' ' || s[i] == '\t' || s[i] == '\n' || s[i] == '\r' || s[i] == '\v' || s[i] == '\f') {
		i += 1
	}
	if i >= len(s) {
		return 0, false
	}
	if s[i] == '+' {
		i += 1
	} else if s[i] == '-' {
		return 0, false
	}
	if i >= len(s) || s[i] < '0' || s[i] > '9' {
		return 0, false
	}
	value = 0
	for i < len(s) {
		if s[i] < '0' || s[i] > '9' {
			return 0, false
		}
		value = value * 10 + int(s[i] - '0')
		if value > 255 {
			return 0, false
		}
		i += 1
	}
	return value, true
}

@(export)
input_map_key_from_id :: proc(id: cstring) -> c.int {
	if id == nil {
		return -1
	}
	id_str := string(id)
	if len(id_str) == 0 {
		return -1
	}
	for k in KEYS {
		if id_str == k.id {
			return c.int(k.code)
		}
	}
	if len(id_str) > 3 && id_str[:3] == "Key" {
		if v, ok := parse_key_numeric_suffix(id_str[3:]); ok {
			return c.int(v)
		}
	}
	return -1
}