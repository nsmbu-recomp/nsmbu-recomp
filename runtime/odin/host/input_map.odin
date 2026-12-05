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