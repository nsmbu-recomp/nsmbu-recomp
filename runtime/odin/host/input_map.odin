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

@(private="file")
control_listed :: proc(a: int) -> bool {
	switch a {
	case 0, 2, 4, 8, 10, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25:
		return true
	case:
		return false
	}
}

@(private="file")
labels_clash :: proc(a, b: int) -> bool {
	if a < 0 || b < 0 || a >= K_ACTION_COUNT || b >= K_ACTION_COUNT || a == b {
		return false
	}
	if ACTION_LABELS[a] != ACTION_LABELS[b] {
		return true
	}
	return control_listed(a) && control_listed(b)
}

@(private="file")
key_clashes :: proc(keys: [^]c.int, action, code: int) -> bool {
	for b in 0 ..< K_ACTION_COUNT {
		if b == action {
			continue
		}
		for k in 0 ..< K_KEYS_PER_ACTION {
			if keys[b * K_KEYS_PER_ACTION + k] == c.int(code) {
				if labels_clash(action, b) {
					return true
				}
				break
			}
		}
	}
	return false
}

@(private="file")
pad_clashes :: proc(pads: [^]c.int, action, pad: int) -> bool {
	for b in 0 ..< K_ACTION_COUNT {
		if b != action && pads[b] == c.int(pad) && labels_clash(action, b) {
			return true
		}
	}
	return false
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
		if code != K_NO_KEY && key_clashes(keys, a, int(code)) {
			return 1
		}
	}
	pad := pads[a]
	if pad != 0 && pad_clashes(pads, a, int(pad)) {
		return 1
	}
	return 0
}

@(private="file")
K_PAD_COUNT :: 26

@(private="file")
users_clash :: proc(users: []int) -> bool {
	for i in 0 ..< len(users) {
		for j in i + 1 ..< len(users) {
			if labels_clash(users[i], users[j]) {
				return true
			}
		}
	}
	return false
}

@(private="file")
key_user_list :: proc(keys: [^]c.int, code: int) -> (users: [K_ACTION_COUNT]int, n: int) {
	if keys == nil || code == int(K_NO_KEY) {
		return
	}
	for a in 0 ..< K_ACTION_COUNT {
		for k in 0 ..< K_KEYS_PER_ACTION {
			if keys[a * K_KEYS_PER_ACTION + k] == c.int(code) {
				users[n] = a
				n += 1
				break
			}
		}
	}
	return
}

@(private="file")
pad_user_list :: proc(pads: [^]c.int, pad: int) -> (users: [K_ACTION_COUNT]int, n: int) {
	if pads == nil || pad == 0 {
		return
	}
	for a in 0 ..< K_ACTION_COUNT {
		if pads[a] == c.int(pad) {
			users[n] = a
			n += 1
		}
	}
	return
}

@(export)
input_map_conflict_count :: proc(keys, pads: [^]c.int) -> c.int {
	if keys == nil || pads == nil {
		return 0
	}
	n: c.int = 0
	for code in 0 ..< 256 {
		users, count := key_user_list(keys, code)
		if users_clash(users[:count]) {
			n += 1
		}
	}
	for p in 1 ..< K_PAD_COUNT {
		users, count := pad_user_list(pads, p)
		if users_clash(users[:count]) {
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

K_PLAYERS :: 4
K_MAPPING_KEYS :: K_ACTION_COUNT * K_KEYS_PER_ACTION

@(export)
input_map_config_to_json :: proc(
	keys, pads: [^]c.int,
	deadzones: [^]f32,
	inverts: [^]c.int,
	sync: c.int,
	out: [^]u8,
	cap: c.int,
) -> c.int {
	if out == nil || cap < 1 {
		return 0
	}
	pos := 0
	need := 0
	sn_write_str(out, cap, &pos, &need, "{\n  \"version\": 2,\n  \"sync\": ")
	if sync != 0 {
		sn_write_str(out, cap, &pos, &need, "true")
	} else {
		sn_write_str(out, cap, &pos, &need, "false")
	}
	sn_write_str(out, cap, &pos, &need, ",\n  \"players\": [\n")
	player_buf: [8192]u8
	for i in 0 ..< K_PLAYERS {
		keys_ptr: [^]c.int = nil
		pads_ptr: [^]c.int = nil
		dz: f32 = 0
		inv: c.int = 0
		if keys != nil {
			keys_ptr = cast([^]c.int)&keys[i * K_MAPPING_KEYS]
		}
		if pads != nil {
			pads_ptr = cast([^]c.int)&pads[i * K_ACTION_COUNT]
		}
		if deadzones != nil {
			dz = deadzones[i]
		}
		if inverts != nil {
			inv = inverts[i]
		}
		input_map_to_json(keys_ptr, pads_ptr, dz, inv, &player_buf[0], 8192)
		player_str := string(cstring(&player_buf[0]))
		sn_write_str(out, cap, &pos, &need, player_str)
		if i + 1 < K_PLAYERS {
			sn_write_byte(out, cap, &pos, &need, ',')
		}
		sn_write_byte(out, cap, &pos, &need, '\n')
	}
	sn_write_str(out, cap, &pos, &need, "  ]\n}\n")
	nul_at := pos
	if nul_at >= int(cap) {
		nul_at = int(cap) - 1
	}
	if nul_at >= 0 {
		out[nul_at] = 0
	}
	return c.int(need)
}

@(private="file")
kVK_TAB :: 0x30

@(private="file")
J_MAX_NODES :: 512
@(private="file")
J_MAX_MEMBERS :: 512
@(private="file")
J_MAX_ARR :: 512
@(private="file")
J_STR_CAP :: 512
@(private="file")
J_KEY_CAP :: 128

@(private="file")
JType :: enum u8 {
	Null,
	Bool,
	Num,
	Str,
	Arr,
	Obj,
}

@(private="file")
JNode :: struct {
	typ:     JType,
	b:       bool,
	n:       f64,
	s_len:   int,
	s:       [J_STR_CAP]u8,
	arr_start, arr_count: int,
	obj_start, obj_count: int,
}

@(private="file")
JMember :: struct {
	key_len: int,
	key:     [J_KEY_CAP]u8,
	val:     int,
}

@(private="file")
JArena :: struct {
	nodes:        [J_MAX_NODES]JNode,
	node_count:   int,
	members:      [J_MAX_MEMBERS]JMember,
	member_count: int,
	arr_slots:    [J_MAX_ARR]int,
	arr_count:    int,
}

@(private="file")
Parser :: struct {
	text:  [^]u8,
	pos:   int,
	end:   int,
	err:   [128]u8,
	err_len: int,
	arena: ^JArena,
}

@(private="file")
parser_fail :: proc(ps: ^Parser, what: cstring) -> bool {
	if ps.err_len == 0 {
		s := string(what)
		n := min(len(s), len(ps.err) - 1)
		for i in 0 ..< n {
			ps.err[i] = s[i]
		}
		ps.err_len = n
		ps.err[ps.err_len] = 0
	}
	return false
}

@(private="file")
parser_ws :: proc(ps: ^Parser) {
	for ps.pos < ps.end {
		c := ps.text[ps.pos]
		if c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f' {
			ps.pos += 1
			continue
		}
		break
	}
}

@(private="file")
utf8_append_buf :: proc(dst: [^]u8, dst_len: ^int, cap: int, cp: u32) {
	if dst == nil || dst_len == nil {
		return
	}
	if dst_len^ >= cap - 1 {
		return
	}
	if cp < 0x80 {
		dst[dst_len^] = u8(cp)
		dst_len^ += 1
		return
	}
	if cp < 0x800 {
		if dst_len^ >= cap - 2 {
			return
		}
		dst[dst_len^] = u8(0xC0 | cp >> 6)
		dst_len^ += 1
		dst[dst_len^] = u8(0x80 | (cp & 0x3F))
		dst_len^ += 1
		return
	}
	if dst_len^ >= cap - 3 {
		return
	}
	dst[dst_len^] = u8(0xE0 | cp >> 12)
	dst_len^ += 1
	dst[dst_len^] = u8(0x80 | ((cp >> 6) & 0x3F))
	dst_len^ += 1
	dst[dst_len^] = u8(0x80 | (cp & 0x3F))
	dst_len^ += 1
}

@(private="file")
utf8_append :: proc(dst: ^[J_STR_CAP]u8, dst_len: ^int, cap: int, cp: u32) {
	if dst_len^ >= cap - 1 {
		return
	}
	if cp < 0x80 {
		dst[dst_len^] = u8(cp)
		dst_len^ += 1
		return
	}
	if cp < 0x800 {
		if dst_len^ >= cap - 2 {
			return
		}
		dst[dst_len^] = u8(0xC0 | cp >> 6)
		dst_len^ += 1
		dst[dst_len^] = u8(0x80 | (cp & 0x3F))
		dst_len^ += 1
		return
	}
	if dst_len^ >= cap - 3 {
		return
	}
	dst[dst_len^] = u8(0xE0 | cp >> 12)
	dst_len^ += 1
	dst[dst_len^] = u8(0x80 | ((cp >> 6) & 0x3F))
	dst_len^ += 1
	dst[dst_len^] = u8(0x80 | (cp & 0x3F))
	dst_len^ += 1
}

@(private="file")
parser_lit :: proc(ps: ^Parser, w: string) -> bool {
	if ps.pos + len(w) > ps.end {
		return false
	}
	for i in 0 ..< len(w) {
		if ps.text[ps.pos + i] != w[i] {
			return false
		}
	}
	ps.pos += len(w)
	return true
}

@(private="file")
arena_alloc_node :: proc(a: ^JArena) -> int {
	if a.node_count >= J_MAX_NODES {
		return -1
	}
	idx := a.node_count
	a.node_count += 1
	return idx
}

@(private="file")
parser_str_into :: proc(ps: ^Parser, dst: [^]u8, dst_cap: int, dst_len: ^int) -> bool {
	if dst_len == nil {
		return parser_fail(ps, "expected string")
	}
	dst_len^ = 0
	if ps.pos >= ps.end || ps.text[ps.pos] != '"' {
		return parser_fail(ps, "expected string")
	}
	ps.pos += 1
	for ps.pos < ps.end && ps.text[ps.pos] != '"' {
		if ps.text[ps.pos] == '\\' {
			ps.pos += 1
			if ps.pos >= ps.end {
				break
			}
			esc := ps.text[ps.pos]
			switch esc {
			case 'n':
				utf8_append_buf(dst, dst_len, dst_cap, '\n')
			case 't':
				utf8_append_buf(dst, dst_len, dst_cap, '\t')
			case 'r':
				utf8_append_buf(dst, dst_len, dst_cap, '\r')
			case 'b':
				utf8_append_buf(dst, dst_len, dst_cap, '\b')
			case 'f':
				utf8_append_buf(dst, dst_len, dst_cap, '\f')
			case 'u':
				ps.pos += 1
				if ps.end - ps.pos < 4 {
					return parser_fail(ps, "bad \\u escape")
				}
				hex: u32 = 0
				for i in 0 ..< 4 {
					ch := ps.text[ps.pos + i]
					d: u32 = 0
					if ch >= '0' && ch <= '9' {
						d = u32(ch - '0')
					} else if ch >= 'a' && ch <= 'f' {
						d = u32(ch - 'a' + 10)
					} else if ch >= 'A' && ch <= 'F' {
						d = u32(ch - 'A' + 10)
					}
					hex = hex * 16 + d
				}
				ps.pos += 4
				utf8_append_buf(dst, dst_len, dst_cap, hex)
				continue
			case:
				utf8_append_buf(dst, dst_len, dst_cap, u32(esc))
			}
			ps.pos += 1
			continue
		}
		utf8_append_buf(dst, dst_len, dst_cap, u32(ps.text[ps.pos]))
		ps.pos += 1
	}
	if ps.pos >= ps.end {
		return parser_fail(ps, "unterminated string")
	}
	ps.pos += 1
	if dst != nil && dst_cap > 0 {
		dst[min(dst_len^, dst_cap - 1)] = 0
	}
	return true
}

@(private="file")
parser_value :: proc(ps: ^Parser, depth: int) -> int {
	if depth > 32 {
		parser_fail(ps, "nested too deep")
		return -1
	}
	parser_ws(ps)
	if ps.pos >= ps.end {
		parser_fail(ps, "unexpected end")
		return -1
	}
	ch := ps.text[ps.pos]
	if ch == '{' {
		idx := arena_alloc_node(ps.arena)
		if idx < 0 {
			parser_fail(ps, "unexpected character")
			return -1
		}
		ps.arena.nodes[idx].typ = .Obj
		ps.pos += 1
		parser_ws(ps)
		obj_start := ps.arena.member_count
		if ps.pos < ps.end && ps.text[ps.pos] == '}' {
			ps.pos += 1
			ps.arena.nodes[idx].obj_start = obj_start
			ps.arena.nodes[idx].obj_count = 0
			return idx
		}
		for {
			parser_ws(ps)
			if ps.arena.member_count >= J_MAX_MEMBERS {
				parser_fail(ps, "unexpected character")
				return -1
			}
			m_i := ps.arena.member_count
			ps.arena.member_count += 1
			if !parser_str_into(ps, &ps.arena.members[m_i].key[0], J_KEY_CAP, &ps.arena.members[m_i].key_len) {
				return -1
			}
			ps.arena.members[m_i].key[ps.arena.members[m_i].key_len] = 0
			parser_ws(ps)
			if ps.pos >= ps.end || ps.text[ps.pos] != ':' {
				parser_fail(ps, "expected ':'")
				return -1
			}
			ps.pos += 1
			child := parser_value(ps, depth + 1)
			if child < 0 {
				return -1
			}
			ps.arena.members[m_i].val = child
			parser_ws(ps)
			if ps.pos < ps.end && ps.text[ps.pos] == ',' {
				ps.pos += 1
				continue
			}
			if ps.pos < ps.end && ps.text[ps.pos] == '}' {
				ps.pos += 1
				ps.arena.nodes[idx].obj_start = obj_start
				ps.arena.nodes[idx].obj_count = ps.arena.member_count - obj_start
				return idx
			}
			parser_fail(ps, "expected ',' or '}'")
			return -1
		}
	}
	if ch == '[' {
		idx := arena_alloc_node(ps.arena)
		if idx < 0 {
			parser_fail(ps, "unexpected character")
			return -1
		}
		ps.arena.nodes[idx].typ = .Arr
		ps.pos += 1
		parser_ws(ps)
		if ps.pos < ps.end && ps.text[ps.pos] == ']' {
			ps.pos += 1
			ps.arena.nodes[idx].arr_start = ps.arena.arr_count
			ps.arena.nodes[idx].arr_count = 0
			return idx
		}
		// Nested arrays allocate slots while a child is parsed. Keep this
		// array's own children aside and copy them into one contiguous span.
		children: [64]int
		child_n := 0
		for {
			child := parser_value(ps, depth + 1)
			if child < 0 {
				return -1
			}
			if child_n >= len(children) {
				parser_fail(ps, "unexpected character")
				return -1
			}
			children[child_n] = child
			child_n += 1
			parser_ws(ps)
			if ps.pos < ps.end && ps.text[ps.pos] == ',' {
				ps.pos += 1
				continue
			}
			if ps.pos < ps.end && ps.text[ps.pos] == ']' {
				ps.pos += 1
				arr_start := ps.arena.arr_count
				if arr_start + child_n > J_MAX_ARR {
					parser_fail(ps, "unexpected character")
					return -1
				}
				for i in 0 ..< child_n {
					ps.arena.arr_slots[arr_start + i] = children[i]
				}
				ps.arena.arr_count = arr_start + child_n
				ps.arena.nodes[idx].arr_start = arr_start
				ps.arena.nodes[idx].arr_count = child_n
				return idx
			}
			parser_fail(ps, "expected ',' or ']'")
			return -1
		}
	}
	if ch == '"' {
		idx := arena_alloc_node(ps.arena)
		if idx < 0 {
			parser_fail(ps, "unexpected character")
			return -1
		}
		ps.arena.nodes[idx].typ = .Str
		if !parser_str_into(ps, &ps.arena.nodes[idx].s[0], J_STR_CAP, &ps.arena.nodes[idx].s_len) {
			return -1
		}
		return idx
	}
	if parser_lit(ps, "true") {
		idx := arena_alloc_node(ps.arena)
		if idx < 0 {
			parser_fail(ps, "unexpected character")
			return -1
		}
		ps.arena.nodes[idx].typ = .Bool
		ps.arena.nodes[idx].b = true
		return idx
	}
	if parser_lit(ps, "false") {
		idx := arena_alloc_node(ps.arena)
		if idx < 0 {
			parser_fail(ps, "unexpected character")
			return -1
		}
		ps.arena.nodes[idx].typ = .Bool
		return idx
	}
	if parser_lit(ps, "null") {
		idx := arena_alloc_node(ps.arena)
		if idx < 0 {
			parser_fail(ps, "unexpected character")
			return -1
		}
		ps.arena.nodes[idx].typ = .Null
		return idx
	}
	idx := arena_alloc_node(ps.arena)
	if idx < 0 {
		parser_fail(ps, "unexpected character")
		return -1
	}
	num_cstr := cstring(&ps.text[ps.pos])
	endp: [^]c.char
	ps.arena.nodes[idx].n = libc.strtod(num_cstr, &endp)
	if endp == cast([^]c.char)(&ps.text[ps.pos]) {
		parser_fail(ps, "unexpected character")
		return -1
	}
	ps.arena.nodes[idx].typ = .Num
	ps.pos = int(uintptr(endp) - uintptr(&ps.text[0]))
	return idx
}

@(private="file")
jnode_get :: proc(a: ^JArena, root: int, key: string) -> int {
	if root < 0 || root >= a.node_count {
		return -1
	}
	node := a.nodes[root]
	if node.typ != .Obj {
		return -1
	}
	for i in 0 ..< node.obj_count {
		m := a.members[node.obj_start + i]
		m_key := string(cstring(&m.key[0]))
		if m_key == key {
			return m.val
		}
	}
	return -1
}

@(private="file")
WarnBuf :: struct {
	buf: [4096]u8,
	len: int,
}

@(private="file")
warn_append_str :: proc(w: ^WarnBuf, s: string) {
	for i in 0 ..< len(s) {
		if w.len >= len(w.buf) - 1 {
			return
		}
		w.buf[w.len] = s[i]
		w.len += 1
	}
	w.buf[w.len] = 0
}

@(private="file")
warn_append_cstr :: proc(w: ^WarnBuf, s: cstring) {
	if s == nil {
		return
	}
	warn_append_str(w, string(s))
}

@(private="file")
write_err_msg :: proc(msg: string, error: [^]u8, error_cap: c.int) {
	if error == nil || error_cap < 1 {
		return
	}
	limit := int(error_cap) - 1
	n := min(len(msg), limit)
	for i in 0 ..< n {
		error[i] = msg[i]
	}
	error[n] = 0
}

@(private="file")
write_json_parse_error :: proc(ps: ^Parser, error: [^]u8, error_cap: c.int) {
	prefix := "JSON: "
	err_str := string(cstring(&ps.err[0]))
	tmp: [256]u8
	pos := 0
	{
		n := min(len(prefix), len(tmp) - 1 - pos)
		for i in 0 ..< n {
			tmp[pos] = prefix[i]
			pos += 1
		}
	}
	{
		n := min(len(err_str), len(tmp) - 1 - pos)
		for i in 0 ..< n {
			tmp[pos] = err_str[i]
			pos += 1
		}
	}
	tmp[pos] = 0
	write_err_msg(string(cstring(&tmp[0])), error, error_cap)
}

@(private="file")
default_key_bind :: proc(keys: [^]c.int, a, k0, k1: c.int) {
	if keys == nil {
		return
	}
	keys[a * K_KEYS_PER_ACTION + 0] = k0
	keys[a * K_KEYS_PER_ACTION + 1] = k1
}

@(private="file")
fill_mapping_defaults :: proc(keys: [^]c.int, pads: [^]c.int, deadzone: ^f32, invert: ^c.int) {
	if keys != nil {
		for i in 0 ..< K_ACTION_COUNT * K_KEYS_PER_ACTION {
			keys[i] = K_NO_KEY
		}
		default_key_bind(keys, 0, 0x28, 0x31)
		default_key_bind(keys, 1, 0x26, K_NO_KEY)
		default_key_bind(keys, 2, 0x25, K_NO_KEY)
		default_key_bind(keys, 3, 0x38, K_NO_KEY)
		default_key_bind(keys, 4, 0x0C, K_NO_KEY)
		default_key_bind(keys, 5, 0x0E, K_NO_KEY)
		default_key_bind(keys, 7, 0x3B, K_NO_KEY)
		default_key_bind(keys, 8, 0x24, K_NO_KEY)
		default_key_bind(keys, 10, 0x04, K_NO_KEY)
		default_key_bind(keys, 11, 0x12, K_NO_KEY)
		default_key_bind(keys, 12, 0x13, K_NO_KEY)
		default_key_bind(keys, 13, 0x14, K_NO_KEY)
		default_key_bind(keys, 14, 0x15, K_NO_KEY)
		default_key_bind(keys, 15, 0x07, K_NO_KEY)
		default_key_bind(keys, 16, 0x09, K_NO_KEY)
		default_key_bind(keys, 17, 0x0D, K_NO_KEY)
		default_key_bind(keys, 18, 0x01, K_NO_KEY)
		default_key_bind(keys, 19, 0x00, K_NO_KEY)
		default_key_bind(keys, 20, 0x02, K_NO_KEY)
		default_key_bind(keys, 21, 0x7E, K_NO_KEY)
		default_key_bind(keys, 22, 0x7D, K_NO_KEY)
		default_key_bind(keys, 23, 0x7B, K_NO_KEY)
		default_key_bind(keys, 24, 0x7C, K_NO_KEY)
		default_key_bind(keys, 25, 0x6D, K_NO_KEY)
	}
	if pads != nil {
		default_pads: [K_ACTION_COUNT]c.int = {
			0, 0, 0, 0,
			5, 6, 7, 8, 9, 10, 11,
			14, 15, 16, 17, 12, 13,
			18, 19, 20, 21, 22, 23, 24, 25,
			0,
		}
		for a in 0 ..< K_ACTION_COUNT {
			pads[a] = default_pads[a]
		}
		for i in 0 ..< 4 {
			pads[i] = FACE_BY_POSITION[i]
		}
	}
	if deadzone != nil {
		deadzone^ = 0
	}
	if invert != nil {
		invert^ = 0
	}
}

@(private="file")
mapping_from_json_arena :: proc(a: ^JArena, root: int, keys: [^]c.int, pads: [^]c.int, deadzone: ^f32, invert: ^c.int, warn: ^WarnBuf) {
	fill_mapping_defaults(keys, pads, deadzone, invert)
	if root < 0 {
		return
	}
	kb := jnode_get(a, root, "keyboard")
	if kb >= 0 && a.nodes[kb].typ == .Obj {
		kb_node := a.nodes[kb]
		for i in 0 ..< kb_node.obj_count {
			m := a.members[kb_node.obj_start + i]
			id_c := cstring(&m.key[0])
			a_idx := input_map_action_from_id(id_c)
			if a_idx < 0 {
				warn_append_str(warn, "unknown input \"")
				warn_append_str(warn, string(id_c))
				warn_append_str(warn, "\"; ")
				continue
			}
			ai := int(a_idx)
			if keys != nil {
				keys[ai * K_KEYS_PER_ACTION + 0] = K_NO_KEY
				keys[ai * K_KEYS_PER_ACTION + 1] = K_NO_KEY
			}
			val := m.val
			if val < 0 {
				continue
			}
			vnode := a.nodes[val]
			str_nodes: [4]int
			str_n := 0
			if vnode.typ == .Arr {
				for j in 0 ..< vnode.arr_count {
					if str_n >= len(str_nodes) {
						break
					}
					str_nodes[str_n] = a.arr_slots[vnode.arr_start + j]
					str_n += 1
				}
			} else if vnode.typ == .Str {
				str_nodes[0] = val
				str_n = 1
			}
			slot := 0
			for j in 0 ..< str_n {
				si := str_nodes[j]
				if si < 0 || a.nodes[si].typ != .Str {
					continue
				}
				k_id := cstring(&a.nodes[si].s[0])
				k_code := input_map_key_from_id(k_id)
				if k_code == K_NO_KEY {
					warn_append_str(warn, "unknown key \"")
					warn_append_str(warn, string(k_id))
					warn_append_str(warn, "\"; ")
					continue
				}
				if input_map_reserved_key(k_code) != nil {
					warn_append_str(warn, "key \"")
					warn_append_str(warn, string(k_id))
					warn_append_str(warn, "\" is an app shortcut; ")
					continue
				}
				if slot < K_KEYS_PER_ACTION && keys != nil {
					keys[ai * K_KEYS_PER_ACTION + slot] = k_code
					slot += 1
				}
			}
		}
	}
	pc := jnode_get(a, root, "controller")
	if pc >= 0 && a.nodes[pc].typ == .Obj {
		pc_node := a.nodes[pc]
		for i in 0 ..< pc_node.obj_count {
			m := a.members[pc_node.obj_start + i]
			id_c := cstring(&m.key[0])
			a_idx := input_map_action_from_id(id_c)
			if a_idx < 0 {
				warn_append_str(warn, "unknown input \"")
				warn_append_str(warn, string(id_c))
				warn_append_str(warn, "\"; ")
				continue
			}
			ai := int(a_idx)
			val := m.val
			if val < 0 {
				continue
			}
			vnode := a.nodes[val]
			if vnode.typ == .Null {
				if pads != nil {
					pads[ai] = 0
				}
				continue
			}
			if vnode.typ != .Str {
				continue
			}
			p_id := cstring(&vnode.s[0])
			pad := input_map_pad_from_id(p_id)
			if pad < 0 {
				warn_append_str(warn, "unknown controller input \"")
				warn_append_str(warn, string(p_id))
				warn_append_str(warn, "\"; ")
				continue
			}
			if pads != nil {
				pads[ai] = pad
			}
		}
	}
	op := jnode_get(a, root, "options")
	if op >= 0 && a.nodes[op].typ == .Obj {
		dz := jnode_get(a, op, "stick_deadzone")
		if dz >= 0 && a.nodes[dz].typ == .Num && deadzone != nil {
			deadzone^ = clamp(f32(a.nodes[dz].n), f32(0), f32(0.9))
		}
		inv := jnode_get(a, op, "invert_camera_y")
		if inv >= 0 && a.nodes[inv].typ == .Bool && invert != nil {
			if a.nodes[inv].b {
				invert^ = 1
			} else {
				invert^ = 0
			}
		}
	}
	if keys != nil {
		for slot in 0 ..< K_KEYS_PER_ACTION {
			if keys[9 * K_KEYS_PER_ACTION + slot] == kVK_TAB {
				keys[9 * K_KEYS_PER_ACTION + slot] = K_NO_KEY
			}
		}
	}
}

@(export)
input_map_from_json :: proc(
	text: cstring,
	keys, pads: [^]c.int,
	deadzone: ^f32,
	invert: ^c.int,
	error: [^]u8,
	error_cap: c.int,
) -> c.int {
	if error != nil && error_cap > 0 {
		error[0] = 0
	}
	if text == nil {
		write_err_msg("JSON: unexpected end", error, error_cap)
		return 0
	}
	text_ptr := cast([^]u8)text
	text_len := 0
	for text_ptr[text_len] != 0 {
		text_len += 1
	}
	arena: JArena
	ps := Parser {
		text       = text_ptr,
		pos        = 0,
		end        = text_len,
		err_len    = 0,
		arena      = &arena,
	}
	root := parser_value(&ps, 0)
	if root < 0 {
		write_json_parse_error(&ps, error, error_cap)
		return 0
	}
	parser_ws(&ps)
	if ps.pos != ps.end {
		write_err_msg("JSON: trailing characters", error, error_cap)
		return 0
	}
	if arena.nodes[root].typ != .Obj {
		write_err_msg("JSON: expected an object", error, error_cap)
		return 0
	}
	warn: WarnBuf
	mapping_from_json_arena(&arena, root, keys, pads, deadzone, invert, &warn)
	if error != nil && error_cap > 0 {
		write_err_msg(string(cstring(&warn.buf[0])), error, error_cap)
	}
	return 1
}

@(private="file")
copy_mapping_player :: proc(
	keys: [^]c.int,
	pads: [^]c.int,
	deadzones: [^]f32,
	inverts: [^]c.int,
	from_i, to_i: int,
) {
	if from_i == to_i {
		return
	}
	if keys != nil {
		for j in 0 ..< K_MAPPING_KEYS {
			keys[to_i * K_MAPPING_KEYS + j] = keys[from_i * K_MAPPING_KEYS + j]
		}
	}
	if pads != nil {
		for j in 0 ..< K_ACTION_COUNT {
			pads[to_i * K_ACTION_COUNT + j] = pads[from_i * K_ACTION_COUNT + j]
		}
	}
	if deadzones != nil {
		deadzones[to_i] = deadzones[from_i]
	}
	if inverts != nil {
		inverts[to_i] = inverts[from_i]
	}
}

@(export)
input_map_config_from_json :: proc(
	text: cstring,
	keys, pads: [^]c.int,
	deadzones: [^]f32,
	inverts: [^]c.int,
	sync: ^c.int,
	error: [^]u8,
	error_cap: c.int,
) -> c.int {
	if error != nil && error_cap > 0 {
		error[0] = 0
	}
	if text == nil {
		write_err_msg("JSON: unexpected end", error, error_cap)
		return 0
	}
	text_ptr := cast([^]u8)text
	text_len := 0
	for text_ptr[text_len] != 0 {
		text_len += 1
	}
	arena: JArena
	ps := Parser {
		text    = text_ptr,
		pos     = 0,
		end     = text_len,
		err_len = 0,
		arena   = &arena,
	}
	root := parser_value(&ps, 0)
	if root < 0 {
		write_json_parse_error(&ps, error, error_cap)
		return 0
	}
	parser_ws(&ps)
	if ps.pos != ps.end {
		write_err_msg("JSON: trailing characters", error, error_cap)
		return 0
	}
	if arena.nodes[root].typ != .Obj {
		write_err_msg("JSON: expected an object", error, error_cap)
		return 0
	}
	sync_val: c.int = 1
	if sync != nil {
		sync^ = 1
	}
	for i in 0 ..< K_PLAYERS {
		keys_ptr: [^]c.int = nil
		pads_ptr: [^]c.int = nil
		dz_ptr: ^f32 = nil
		inv_ptr: ^c.int = nil
		if keys != nil {
			keys_ptr = cast([^]c.int)&keys[i * K_MAPPING_KEYS]
		}
		if pads != nil {
			pads_ptr = cast([^]c.int)&pads[i * K_ACTION_COUNT]
		}
		if deadzones != nil {
			dz_ptr = &deadzones[i]
		}
		if inverts != nil {
			inv_ptr = &inverts[i]
		}
		fill_mapping_defaults(keys_ptr, pads_ptr, dz_ptr, inv_ptr)
	}
	warn: WarnBuf
	players_node := jnode_get(&arena, root, "players")
	if players_node >= 0 && arena.nodes[players_node].typ == .Arr {
		vnode := arena.nodes[players_node]
		n := vnode.arr_count
		if n > K_PLAYERS {
			n = K_PLAYERS
		}
		for i in 0 ..< n {
			child := arena.arr_slots[vnode.arr_start + i]
			keys_ptr: [^]c.int = nil
			pads_ptr: [^]c.int = nil
			dz_ptr: ^f32 = nil
			inv_ptr: ^c.int = nil
			if keys != nil {
				keys_ptr = cast([^]c.int)&keys[i * K_MAPPING_KEYS]
			}
			if pads != nil {
				pads_ptr = cast([^]c.int)&pads[i * K_ACTION_COUNT]
			}
			if deadzones != nil {
				dz_ptr = &deadzones[i]
			}
			if inverts != nil {
				inv_ptr = &inverts[i]
			}
			mapping_from_json_arena(&arena, child, keys_ptr, pads_ptr, dz_ptr, inv_ptr, &warn)
		}
	} else {
		keys0: [K_MAPPING_KEYS]c.int
		pads0: [K_ACTION_COUNT]c.int
		dz0: f32
		inv0: c.int
		mapping_from_json_arena(&arena, root, &keys0[0], &pads0[0], &dz0, &inv0, &warn)
		for i in 0 ..< K_PLAYERS {
			if keys != nil {
				for j in 0 ..< K_MAPPING_KEYS {
					keys[i * K_MAPPING_KEYS + j] = keys0[j]
				}
			}
			if pads != nil {
				for j in 0 ..< K_ACTION_COUNT {
					pads[i * K_ACTION_COUNT + j] = pads0[j]
				}
			}
			if deadzones != nil {
				deadzones[i] = dz0
			}
			if inverts != nil {
				inverts[i] = inv0
			}
		}
	}
	sync_node := jnode_get(&arena, root, "sync")
	if sync_node >= 0 && arena.nodes[sync_node].typ == .Bool {
		if arena.nodes[sync_node].b {
			sync_val = 1
		} else {
			sync_val = 0
		}
		if sync != nil {
			sync^ = sync_val
		}
	}
	if sync_val != 0 {
		for i in 1 ..< K_PLAYERS {
			copy_mapping_player(keys, pads, deadzones, inverts, 0, i)
		}
	}
	if error != nil && error_cap > 0 {
		write_err_msg(string(cstring(&warn.buf[0])), error, error_cap)
	}
	return 1
}
