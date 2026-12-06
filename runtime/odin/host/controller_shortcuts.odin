package host

import "core:c"

slot_down :: proc(table: [^]c.int, actions, per, action: int, keys: [^]u8) -> bool {
	if table == nil || keys == nil || action < 0 || action >= actions || per <= 0 {
		return false
	}
	base := action * per
	for i in 0 ..< per {
		k := int(table[base + i])
		if k >= 0 && k < 256 && keys[k] != 0 {
			return true
		}
	}
	return false
}

@(export)
shortcut_start_select :: proc(table: [^]c.int, actions, per, plus, minus: c.int, keys: [^]u8, out: ^c.int) {
	if out == nil {
		return
	}
	plus_down := slot_down(table, int(actions), int(per), int(plus), keys)
	minus_down := slot_down(table, int(actions), int(per), int(minus), keys)
	on := plus_down && minus_down
	out^ = 1 if on else 0
}

@(export)
shortcut_settings_press :: proc(home_edge, r3_edge: c.int, out: ^c.int) {
	if out == nil {
		return
	}
	on := home_edge != 0 || r3_edge != 0
	out^ = 1 if on else 0
}

@(export)
shortcut_combo_edge :: proc(a, b, prev_a, prev_b: c.int, out: ^c.int) {
	if out == nil {
		return
	}
	now := a != 0 && b != 0
	prev := prev_a != 0 && prev_b != 0
	on := now && !prev
	out^ = 1 if on else 0
}
