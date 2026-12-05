package host

import "core:c"
import "core:c/libc"
import "core:math"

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
ACTION_LABELS: [26]string = {
	"Jump", "Jump", "Run", "Run", "Spin", "Spin", "Spin", "Spin",
	"Pause", "Bubble, zoom out", "Settings",
	"Climb", "Crouch", "Walk left", "Walk right",
	"Left stick press", "Settings",
	"Climb", "Crouch", "Walk left", "Walk right",
	"Right stick up", "Right stick down", "Right stick left", "Right stick right",
	"Screenshot",
}

@(export)
input_map_action_label :: proc(a: c.int) -> cstring {
	if a < 0 || a >= len(ACTION_LABELS) {
		return ""
	}
	return cstring(raw_data(ACTION_LABELS[a]))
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

@(private="file")
PAD_LABELS: [26]string = {
	"",
	"A / Cross / South", "B / Circle / East", "X / Square / West", "Y / Triangle / North",
	"LB / L1", "RB / R1", "LT / L2", "RT / R2",
	"Menu / Options", "View / Share", "Home / Guide",
	"Left stick click", "Right stick click",
	"D-pad ↑", "D-pad ↓", "D-pad ←", "D-pad →",
	"Left stick ↑", "Left stick ↓", "Left stick ←", "Left stick →",
	"Right stick ↑", "Right stick ↓", "Right stick ←", "Right stick →",
}

@(export)
input_map_pad_label :: proc(p: c.int) -> cstring {
	if p <= 0 || p >= len(PAD_LABELS) {
		return ""
	}
	return cstring(raw_data(PAD_LABELS[p]))
}

@(private="file")
PAD_SHORT: [26]string = {
	"",
	"A", "B", "X", "Y", "LB", "RB", "LT", "RT", "Menu", "View", "Home", "L3", "R3",
	"D-pad ↑", "D-pad ↓", "D-pad ←", "D-pad →", "LS ↑", "LS ↓", "LS ←", "LS →", "RS ↑", "RS ↓", "RS ←", "RS →",
}

@(export)
input_map_pad_short_label :: proc(p: c.int) -> cstring {
	if p <= 0 || p >= len(PAD_SHORT) {
		return ""
	}
	return cstring(raw_data(PAD_SHORT[p]))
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
	code:  i32,
	id:    string,
	label: string,
}

// Matches kKeys in runtime/src/input/input_map.cpp (code, id, label) order.
@(private="file")
KEYS: [103]Key_Entry = {
	{0x00, "A", "A"}, {0x0B, "B", "B"}, {0x08, "C", "C"}, {0x02, "D", "D"},
	{0x0E, "E", "E"}, {0x03, "F", "F"}, {0x05, "G", "G"}, {0x04, "H", "H"},
	{0x22, "I", "I"}, {0x26, "J", "J"}, {0x28, "K", "K"}, {0x25, "L", "L"},
	{0x2E, "M", "M"}, {0x2D, "N", "N"}, {0x1F, "O", "O"}, {0x23, "P", "P"},
	{0x0C, "Q", "Q"}, {0x0F, "R", "R"}, {0x01, "S", "S"}, {0x11, "T", "T"},
	{0x20, "U", "U"}, {0x09, "V", "V"}, {0x0D, "W", "W"}, {0x07, "X", "X"},
	{0x10, "Y", "Y"}, {0x06, "Z", "Z"},
	{0x1D, "0", "0"}, {0x12, "1", "1"}, {0x13, "2", "2"}, {0x14, "3", "3"},
	{0x15, "4", "4"}, {0x17, "5", "5"}, {0x16, "6", "6"}, {0x1A, "7", "7"},
	{0x1C, "8", "8"}, {0x19, "9", "9"},
	{0x1B, "Minus", "-"}, {0x18, "Equal", "="}, {0x21, "LeftBracket", "["}, {0x1E, "RightBracket", "]"},
	{0x2A, "Backslash", "\\"}, {0x29, "Semicolon", ";"}, {0x27, "Quote", "'"}, {0x2B, "Comma", ","},
	{0x2F, "Period", "."}, {0x2C, "Slash", "/"}, {0x32, "Grave", "`"},
	{0x0A, "Section", "§"},
	{0x31, "Space", "Space"}, {0x24, "Return", "Return"}, {0x30, "Tab", "Tab"},
	{0x33, "Backspace", "Delete ⌫"}, {0x75, "ForwardDelete", "Forward Delete ⌦"},
	{0x35, "Escape", "Esc"},
	{0x38, "LeftShift", "Left Shift"}, {0x3C, "RightShift", "Right Shift"},
	{0x3B, "LeftControl", "Left Control"}, {0x3E, "RightControl", "Right Control"},
	{0x3A, "LeftOption", "Left Option"}, {0x3D, "RightOption", "Right Option"},
	{0x39, "CapsLock", "Caps Lock"},
	{0x7E, "Up", "↑"}, {0x7D, "Down", "↓"}, {0x7B, "Left", "←"}, {0x7C, "Right", "→"},
	{0x73, "HomeKey", "Home"}, {0x77, "End", "End"}, {0x74, "PageUp", "Page Up"}, {0x79, "PageDown", "Page Down"},
	{0x7A, "F1", "F1"}, {0x78, "F2", "F2"}, {0x63, "F3", "F3"}, {0x76, "F4", "F4"},
	{0x60, "F5", "F5"}, {0x61, "F6", "F6"}, {0x62, "F7", "F7"}, {0x64, "F8", "F8"},
	{0x65, "F9", "F9"}, {0x6D, "F10", "F10"}, {0x67, "F11", "F11"}, {0x6F, "F12", "F12"},
	{0x69, "F13", "F13"}, {0x6B, "F14", "F14"}, {0x71, "F15", "F15"}, {0x6A, "F16", "F16"},
	{0x52, "Keypad0", "Keypad 0"}, {0x53, "Keypad1", "Keypad 1"}, {0x54, "Keypad2", "Keypad 2"}, {0x55, "Keypad3", "Keypad 3"},
	{0x56, "Keypad4", "Keypad 4"}, {0x57, "Keypad5", "Keypad 5"}, {0x58, "Keypad6", "Keypad 6"}, {0x59, "Keypad7", "Keypad 7"},
	{0x5B, "Keypad8", "Keypad 8"}, {0x5C, "Keypad9", "Keypad 9"},
	{0x41, "KeypadDecimal", "Keypad ."}, {0x43, "KeypadMultiply", "Keypad *"}, {0x45, "KeypadPlus", "Keypad +"},
	{0x4E, "KeypadMinus", "Keypad -"}, {0x4B, "KeypadDivide", "Keypad /"}, {0x4C, "KeypadEnter", "Keypad Enter"},
	{0x51, "KeypadEquals", "Keypad ="}, {0x47, "KeypadClear", "Keypad Clear"},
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
write_key_numeric_suffix :: proc(prefix: string, code: i32, out: [^]u8, cap: c.int) {
	if out == nil || cap < 1 {
		return
	}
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

@(private="file")
write_key_fallback :: proc(code: i32, out: [^]u8, cap: c.int) {
	write_key_numeric_suffix("Key", code, out, cap)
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

@(export)
input_map_key_label :: proc(code: c.int, out: [^]u8, cap: c.int) {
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
			write_cstring(k.label, out, cap)
			return
		}
	}
	write_key_numeric_suffix("Key ", c, out, cap)
}

@(private="file")
KEYPAD_PREFIX :: "Keypad "

@(private="file")
write_num_keypad_short :: proc(suffix: string, out: [^]u8, cap: c.int) {
	if out == nil || cap < 1 {
		return
	}
	prefix := "Num "
	limit := int(cap - 1)
	pos := 0
	for i in 0 ..< len(prefix) {
		if pos >= limit {
			out[pos] = 0
			return
		}
		out[pos] = prefix[i]
		pos += 1
	}
	for i in 0 ..< len(suffix) {
		if pos >= limit {
			out[pos] = 0
			return
		}
		out[pos] = suffix[i]
		pos += 1
	}
	out[pos] = 0
}

@(export)
input_map_key_short_label :: proc(code: c.int, out: [^]u8, cap: c.int) {
	if out == nil || cap < 1 {
		return
	}
	c := i32(code)
	switch c {
	case 0x38:
		write_cstring("L ⇧", out, cap)
		return
	case 0x3C:
		write_cstring("R ⇧", out, cap)
		return
	case 0x3B:
		write_cstring("L ⌃", out, cap)
		return
	case 0x3E:
		write_cstring("R ⌃", out, cap)
		return
	case 0x3A:
		write_cstring("L ⌥", out, cap)
		return
	case 0x3D:
		write_cstring("R ⌥", out, cap)
		return
	case 0x39:
		write_cstring("⇪", out, cap)
		return
	case 0x33:
		write_cstring("⌫", out, cap)
		return
	case 0x75:
		write_cstring("⌦", out, cap)
		return
	case 0x74:
		write_cstring("PgUp", out, cap)
		return
	case 0x79:
		write_cstring("PgDn", out, cap)
		return
	case 0x4C:
		write_cstring("Num ⏎", out, cap)
		return
	}
	label_buf: [64]u8
	input_map_key_label(code, &label_buf[0], 64)
	label := string(cstring(&label_buf[0]))
	if len(label) >= len(KEYPAD_PREFIX) && label[:len(KEYPAD_PREFIX)] == KEYPAD_PREFIX {
		write_num_keypad_short(label[len(KEYPAD_PREFIX):], out, cap)
		return
	}
	write_cstring(label, out, cap)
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

// macOS virtual key codes from runtime/src/platform/keycodes.h
@(private="file")
kVK_ANSI_6 :: 0x16
@(private="file")
kVK_ANSI_8 :: 0x1C
@(private="file")
kVK_ANSI_9 :: 0x19
@(private="file")
kVK_ANSI_P :: 0x23
@(private="file")
kVK_ANSI_N :: 0x2D
@(private="file")
kVK_ANSI_M :: 0x2E
@(private="file")
kVK_ANSI_Grave :: 0x32
@(private="file")
kVK_Escape :: 0x35
@(private="file")
kVK_RightCommand :: 0x36
@(private="file")
kVK_Command :: 0x37
@(private="file")
kVK_F5 :: 0x60
@(private="file")
kVK_F3 :: 0x63
@(private="file")
kVK_F12 :: 0x6F
@(private="file")
kVK_F4 :: 0x76
@(private="file")
kVK_F2 :: 0x78
@(private="file")
kVK_F1 :: 0x7A

@(export)
input_map_reserved_key :: proc(code: c.int) -> cstring {
	switch code {
	case kVK_ANSI_M:
		return "Audio › Mute"
	case kVK_ANSI_N:
		return "Graphics › Anisotropic filtering"
	case kVK_ANSI_6:
		return "Graphics › 60 fps: frame interpolation"
	case kVK_ANSI_8:
		return "Graphics › FXAA"
	case kVK_ANSI_9:
		return "Graphics › Record sound activity"
	case kVK_ANSI_P:
		return "Graphics › Capture frame"
	case kVK_ANSI_Grave, kVK_F12:
		return "the settings overlay (` or F12)"
	case kVK_F1, kVK_F2, kVK_F3, kVK_F4, kVK_F5:
		return "Save States (F1-F5 load, Shift+F1-F5 save)"
	case kVK_Escape:
		return "cancelling a key assignment"
	case kVK_Command, kVK_RightCommand:
		return "menu shortcuts (⌘)"
	case:
		return nil
	}
}

@(export)
input_map_face_layout_label :: proc(layout: c.int) -> cstring {
	switch layout {
	case 0:
		return "by position (Nintendo)"
	case 1:
		return "by label (Xbox)"
	case:
		return "custom"
	}
}

// Pad: kPadB=2, kPadA=1, kPadY=4, kPadX=3 vs kPadA=1, kPadB=2, kPadX=3, kPadY=4
@(private="file")
FACE_BY_POSITION: [4]c.int = {2, 1, 4, 3}
@(private="file")
FACE_BY_LABEL: [4]c.int = {1, 2, 3, 4}

@(export)
input_map_apply_face_layout :: proc(layout, a, b, x, y: c.int, out_a, out_b, out_x, out_y: ^c.int) {
	src: [4]c.int
	if layout == 2 {
		src = {a, b, x, y}
	} else if layout == 1 {
		src = FACE_BY_LABEL
	} else {
		src = FACE_BY_POSITION
	}
	if out_a != nil {
		out_a^ = src[0]
	}
	if out_b != nil {
		out_b^ = src[1]
	}
	if out_x != nil {
		out_x^ = src[2]
	}
	if out_y != nil {
		out_y^ = src[3]
	}
}

@(export)
input_map_face_layout :: proc(a, b, x, y: c.int) -> c.int {
	pads := [4]c.int{a, b, x, y}
	pos := true
	lab := true
	for i in 0 ..< 4 {
		pos = pos && pads[i] == FACE_BY_POSITION[i]
		lab = lab && pads[i] == FACE_BY_LABEL[i]
	}
	if pos {
		return 0
	}
	if lab {
		return 1
	}
	return 2
}

// position_pad: face-by-position for actions 0..3, else Mapping::defaults().pad[action].
@(private="file")
POSITION_PAD: [26]c.int = {
	2, 1, 4, 3,
	5, 6, 7, 8, 9, 10, 11,
	14, 15, 16, 17, 12, 13,
	18, 19, 20, 21, 22, 23, 24, 25,
	0,
}

@(export)
input_map_position_pad :: proc(action: c.int) -> c.int {
	if action < 0 || action >= len(POSITION_PAD) {
		return 0
	}
	return POSITION_PAD[action]
}

@(private="file")
K_ACTION_COUNT :: 26
@(private="file")
K_KEYS_PER_ACTION :: 2
@(private="file")
K_NO_KEY :: -1

@(export)
input_map_key_users :: proc(keys: [^]c.int, code, except: c.int, out: [^]c.int, cap: c.int) -> c.int {
	if keys == nil {
		return 0
	}
	if code == K_NO_KEY {
		return 0
	}
	n := 0
	for a in 0 ..< K_ACTION_COUNT {
		if a == int(except) {
			continue
		}
		matched := false
		for k in 0 ..< K_KEYS_PER_ACTION {
			if keys[a * K_KEYS_PER_ACTION + k] == code {
				matched = true
				break
			}
		}
		if matched {
			if out != nil && n < int(cap) {
				out[n] = c.int(a)
			}
			n += 1
		}
	}
	return c.int(n)
}

@(export)
input_map_pad_users :: proc(pads: [^]c.int, pad, except: c.int, out: [^]c.int, cap: c.int) -> c.int {
	if pads == nil {
		return 0
	}
	if pad == 0 {
		return 0
	}
	n := 0
	for a in 0 ..< K_ACTION_COUNT {
		if a == int(except) {
			continue
		}
		if pads[a] == pad {
			if out != nil && n < int(cap) {
				out[n] = c.int(a)
			}
			n += 1
		}
	}
	return c.int(n)
}

@(export)
input_map_has_conflict :: proc(keys, pads: [^]c.int, action: c.int) -> c.int {
	if keys == nil || pads == nil {
		return 0
	}
	if action < 0 || action >= K_ACTION_COUNT {
		return 0
	}
	a := int(action)
	for k in 0 ..< K_KEYS_PER_ACTION {
		code := keys[a * K_KEYS_PER_ACTION + k]
		if code != K_NO_KEY {
			if input_map_key_users(keys, code, action, nil, 0) > 0 {
				return 1
			}
		}
	}
	pad := pads[a]
	if pad != 0 {
		if input_map_pad_users(pads, pad, action, nil, 0) > 0 {
			return 1
		}
	}
	return 0
}

@(private="file")
K_PAD_COUNT :: 26

@(export)
input_map_conflict_count :: proc(keys, pads: [^]c.int) -> c.int {
	if keys == nil || pads == nil {
		return 0
	}
	n: c.int = 0
	for code in 0 ..< 256 {
		if input_map_key_users(keys, c.int(code), K_NO_KEY, nil, 0) > 1 {
			n += 1
		}
	}
	for p in 1 ..< K_PAD_COUNT {
		if input_map_pad_users(pads, c.int(p), K_NO_KEY, nil, 0) > 1 {
			n += 1
		}
	}
	return n
}

@(private="file")
K_L_UP :: 17
@(private="file")
K_L_DOWN :: 18
@(private="file")
K_L_LEFT :: 19
@(private="file")
K_L_RIGHT :: 20
@(private="file")
K_R_UP :: 21
@(private="file")
K_R_DOWN :: 22
@(private="file")
K_R_LEFT :: 23
@(private="file")
K_R_RIGHT :: 24
@(private="file")
K_DIAGONAL_SCALE :: f32(0.7071)

@(export)
input_map_keyboard_state :: proc(
	binds: [^]c.int,
	invert: c.int,
	down: [^]u8,
	buttons: ^u32,
	lx, ly, rx, ry: ^f32,
) {
	if binds == nil || down == nil {
		if buttons != nil {
			buttons^ = 0
		}
		if lx != nil {
			lx^ = 0
		}
		if ly != nil {
			ly^ = 0
		}
		if rx != nil {
			rx^ = 0
		}
		if ry != nil {
			ry^ = 0
		}
		return
	}
	v: [K_ACTION_COUNT]f32
	for a in 0 ..< K_ACTION_COUNT {
		v[a] = 0
		for k in 0 ..< K_KEYS_PER_ACTION {
			code := binds[a * K_KEYS_PER_ACTION + k]
			if code >= 0 && code < 256 && down[code] != 0 {
				v[a] = 1
			}
		}
	}
	b: u32 = 0
	for a in 0 ..< K_ACTION_COUNT {
		if v[a] != 0 {
			bit := input_map_action_bit(c.int(a))
			if bit != 0 {
				b |= bit
			}
		}
	}
	out_lx := v[K_L_RIGHT] - v[K_L_LEFT]
	out_ly := v[K_L_UP] - v[K_L_DOWN]
	out_rx := v[K_R_RIGHT] - v[K_R_LEFT]
	out_ry := v[K_R_UP] - v[K_R_DOWN]
	if out_lx != 0 && out_ly != 0 {
		out_lx *= K_DIAGONAL_SCALE
		out_ly *= K_DIAGONAL_SCALE
	}
	if invert != 0 {
		out_ry = -out_ry
	}
	if buttons != nil {
		buttons^ = b
	}
	if lx != nil {
		lx^ = out_lx
	}
	if ly != nil {
		ly^ = out_ly
	}
	if rx != nil {
		rx^ = out_rx
	}
	if ry != nil {
		ry^ = out_ry
	}
}

@(private="file")
K_PAD_NONE :: 0

@(private="file")
K_A :: 0
@(private="file")
K_Y :: 3
@(private="file")
K_PLUS :: 8
@(private="file")
K_D_UP :: 11
@(private="file")
K_D_DOWN :: 12
@(private="file")
K_D_LEFT :: 13
@(private="file")
K_D_RIGHT :: 14

@(private="file")
K_PAD_MENU :: 9
@(private="file")
K_PAD_D_UP :: 14
@(private="file")
K_PAD_D_DOWN :: 15
@(private="file")
K_PAD_D_LEFT :: 16
@(private="file")
K_PAD_D_RIGHT :: 17
@(private="file")
K_PAD_LS_UP :: 18
@(private="file")
K_PAD_LS_DOWN :: 19
@(private="file")
K_PAD_LS_LEFT :: 20
@(private="file")
K_PAD_LS_RIGHT :: 21

@(private="file")
INPUT_K_UP :: u32(0x0200)
@(private="file")
INPUT_K_DOWN :: u32(0x0100)
@(private="file")
INPUT_K_LEFT :: u32(0x0800)
@(private="file")
INPUT_K_RIGHT :: u32(0x0400)

@(private="file")
apply_deadzone :: proc(x, y: ^f32, dz: f32) {
	len := math.sqrt(x^ * x^ + y^ * y^)
	if dz <= 0 {
		return
	}
	if len <= dz {
		x^ = 0
		y^ = 0
		return
	}
	scale := min(f32(1), (len - dz) / (1 - dz)) / len
	x^ *= scale
	y^ *= scale
}

@(private="file")
controller_fallback :: proc(menu: c.int, values: [^]f32, action, physical: c.int, buttons: ^u32) {
	if menu == 0 {
		return
	}
	if physical <= K_PAD_NONE || physical >= K_PAD_COUNT {
		return
	}
	if values[physical] > 0.5 {
		bit := input_map_action_bit(action)
		if bit != 0 {
			buttons^ |= bit
		}
	}
}

@(export)
input_map_controller_state :: proc(
	pads: [^]c.int,
	deadzone: f32,
	invert: c.int,
	menu: c.int,
	values: [^]f32,
	buttons: ^u32,
	lx, ly, rx, ry: ^f32,
) {
	if pads == nil || values == nil {
		if buttons != nil {
			buttons^ = 0
		}
		if lx != nil {
			lx^ = 0
		}
		if ly != nil {
			ly^ = 0
		}
		if rx != nil {
			rx^ = 0
		}
		if ry != nil {
			ry^ = 0
		}
		return
	}
	v: [K_ACTION_COUNT]f32
	for a in 0 ..< K_ACTION_COUNT {
		p := pads[a]
		if p > K_PAD_NONE && p < K_PAD_COUNT {
			v[a] = values[p]
		} else {
			v[a] = 0
		}
	}
	b: u32 = 0
	for a in 0 ..< K_ACTION_COUNT {
		if input_map_action_bit(c.int(a)) != 0 && v[a] > 0.5 {
			b |= input_map_action_bit(c.int(a))
		}
	}
	out_lx := v[K_L_RIGHT] - v[K_L_LEFT]
	out_ly := v[K_L_UP] - v[K_L_DOWN]
	out_rx := v[K_R_RIGHT] - v[K_R_LEFT]
	out_ry := v[K_R_UP] - v[K_R_DOWN]
	dz := clamp(deadzone, f32(0), f32(0.9))
	apply_deadzone(&out_lx, &out_ly, dz)
	apply_deadzone(&out_rx, &out_ry, dz)
	if invert != 0 {
		out_ry = -out_ry
	}
	for a in K_A ..= K_Y {
		controller_fallback(menu, values, c.int(a), input_map_position_pad(c.int(a)), &b)
	}
	controller_fallback(menu, values, K_PLUS, K_PAD_MENU, &b)
	controller_fallback(menu, values, K_D_UP, K_PAD_D_UP, &b)
	controller_fallback(menu, values, K_D_DOWN, K_PAD_D_DOWN, &b)
	controller_fallback(menu, values, K_D_LEFT, K_PAD_D_LEFT, &b)
	controller_fallback(menu, values, K_D_RIGHT, K_PAD_D_RIGHT, &b)
	stick_unbound :=
		pads[K_L_UP] == K_PAD_NONE &&
		pads[K_L_DOWN] == K_PAD_NONE &&
		pads[K_L_LEFT] == K_PAD_NONE &&
		pads[K_L_RIGHT] == K_PAD_NONE
	if menu != 0 || stick_unbound {
		ls_lx := values[K_PAD_LS_RIGHT] - values[K_PAD_LS_LEFT]
		ls_ly := values[K_PAD_LS_UP] - values[K_PAD_LS_DOWN]
		apply_deadzone(&ls_lx, &ls_ly, dz)
		if stick_unbound || math.abs(ls_lx) > math.abs(out_lx) {
			out_lx = ls_lx
		}
		if stick_unbound || math.abs(ls_ly) > math.abs(out_ly) {
			out_ly = ls_ly
		}
	}
	if out_lx <= -0.5 {
		b &= ~INPUT_K_LEFT
	}
	if out_lx >= 0.5 {
		b &= ~INPUT_K_RIGHT
	}
	if out_ly >= 0.5 {
		b &= ~INPUT_K_UP
	}
	if out_ly <= -0.5 {
		b &= ~INPUT_K_DOWN
	}
	if buttons != nil {
		buttons^ = b
	}
	if lx != nil {
		lx^ = out_lx
	}
	if ly != nil {
		ly^ = out_ly
	}
	if rx != nil {
		rx^ = out_rx
	}
	if ry != nil {
		ry^ = out_ry
	}
}

@(private="file")
TO_JSON_OPT_FMT :: cstring("  },\n  \"options\": {\n    \"stick_deadzone\": %.3g,\n    \"invert_camera_y\": %s\n  }\n}\n")

@(private="file")
sn_write_byte :: proc(out: [^]u8, cap: c.int, pos: ^int, need: ^int, b: u8) {
	need^ += 1
	if out == nil || cap < 1 {
		return
	}
	p := pos^
	limit := int(cap) - 1
	if p < limit {
		out[p] = b
		pos^ = p + 1
	}
}

@(private="file")
sn_write_str :: proc(out: [^]u8, cap: c.int, pos: ^int, need: ^int, s: string) {
	for i in 0 ..< len(s) {
		sn_write_byte(out, cap, pos, need, s[i])
	}
}

@(private="file")
write_json_quote :: proc(out: [^]u8, cap: c.int, pos: ^int, need: ^int, s: string) {
	sn_write_byte(out, cap, pos, need, '"')
	for i in 0 ..< len(s) {
		c := s[i]
		if c == '"' || c == '\\' {
			sn_write_byte(out, cap, pos, need, '\\')
		}
		sn_write_byte(out, cap, pos, need, c)
	}
	sn_write_byte(out, cap, pos, need, '"')
}

@(export)
input_map_to_json :: proc(
	binds, pads: [^]c.int,
	deadzone: f32,
	invert: c.int,
	out: [^]u8,
	cap: c.int,
) -> c.int {
	if out == nil || cap < 1 {
		return 0
	}
	pos := 0
	need := 0
	sn_write_str(out, cap, &pos, &need, "{\n  \"version\": 1,\n  \"keyboard\": {\n")
	for a in 0 ..< K_ACTION_COUNT {
		sn_write_str(out, cap, &pos, &need, "    ")
		action := string(input_map_action_id(c.int(a)))
		write_json_quote(out, cap, &pos, &need, action)
		sn_write_str(out, cap, &pos, &need, ": [")
		first := true
		for k in 0 ..< K_KEYS_PER_ACTION {
			code := K_NO_KEY
			if binds != nil {
				code = int(binds[a * K_KEYS_PER_ACTION + k])
			}
			if code == K_NO_KEY {
				continue
			}
			key_buf: [32]u8
			input_map_key_id(c.int(code), &key_buf[0], 32)
			key_str := string(cstring(&key_buf[0]))
			if !first {
				sn_write_str(out, cap, &pos, &need, ", ")
			}
			write_json_quote(out, cap, &pos, &need, key_str)
			first = false
		}
		if a + 1 < K_ACTION_COUNT {
			sn_write_str(out, cap, &pos, &need, "],\n")
		} else {
			sn_write_str(out, cap, &pos, &need, "]\n")
		}
	}
	sn_write_str(out, cap, &pos, &need, "  },\n  \"controller\": {\n")
	for a in 0 ..< K_ACTION_COUNT {
		sn_write_str(out, cap, &pos, &need, "    ")
		action := string(input_map_action_id(c.int(a)))
		write_json_quote(out, cap, &pos, &need, action)
		sn_write_str(out, cap, &pos, &need, ": ")
		pad := K_PAD_NONE
		if pads != nil {
			pad = int(pads[a])
		}
		if pad == K_PAD_NONE {
			sn_write_str(out, cap, &pos, &need, "null")
		} else {
			pad_str := string(input_map_pad_id(c.int(pad)))
			write_json_quote(out, cap, &pos, &need, pad_str)
		}
		if a + 1 < K_ACTION_COUNT {
			sn_write_str(out, cap, &pos, &need, ",\n")
		} else {
			sn_write_str(out, cap, &pos, &need, "\n")
		}
	}
	invert_str: cstring = "false"
	if invert != 0 {
		invert_str = "true"
	}
	opt_buf: [160]u8
	opt_len := libc.snprintf(
		cast([^]c.char)(&opt_buf[0]),
		160,
		TO_JSON_OPT_FMT,
		f64(deadzone),
		invert_str,
	)
	if opt_len > 0 {
		n := int(opt_len)
		for i in 0 ..< n {
			sn_write_byte(out, cap, &pos, &need, opt_buf[i])
		}
	}
	nul_at := pos
	if nul_at >= int(cap) {
		nul_at = int(cap) - 1
	}
	if nul_at >= 0 {
		out[nul_at] = 0
	}
	return c.int(need)
}
