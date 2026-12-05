package host

import "core:c"

@(export)
map_menu_tile_from_center :: proc(cx, cy, w, h: f32, x, y, rw, rh: ^f32) {
	if x == nil || y == nil || rw == nil || rh == nil {
		return
	}
	rw^ = w
	rh^ = h
	x^ = (cx + 640.0) - w * 0.5
	y^ = (360.0 - cy) - h * 0.5
}

@(export)
map_menu_column_tile :: proc(col, row_y: f32, x, y, rw, rh: ^f32) {
	if x == nil || y == nil || rw == nil || rh == nil {
		return
	}
	map_menu_tile_from_center(col, 25.0 + row_y, 416.0, 268.0, x, y, rw, rh)
}

@(export)
map_menu_settings_tile :: proc(x, y, rw, rh: ^f32) {
	if x == nil || y == nil || rw == nil || rh == nil {
		return
	}
	map_menu_column_tile(424.0, -114.0, x, y, rw, rh)
}

@(export)
map_menu_bottom_column :: proc(current_x: f32) -> f32 {
	if current_x < -50.0 {
		return -424.0
	}
	return 0.0
}

@(export)
map_menu_overlap :: proc(ax, ay, aw, ah, bx, by, bw, bh: f32) -> c.bool {
	return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah
}

@(export)
map_menu_contains :: proc(rx, ry, rw, rh, x, y: f32) -> c.bool {
	return x >= rx && x < rx + rw && y >= ry && y < ry + rh
}

@(export)
map_menu_window_to_screen :: proc(nx, ny, win_w, win_h, ox, oy, ow, oh: f32, sx, sy: ^f32) -> c.bool {
	if sx == nil || sy == nil {
		return false
	}
	if !(win_w > 1 && win_h > 1 && ow > 1 && oh > 1) {
		return false
	}
	px := nx * win_w
	py := ny * win_h
	if px < ox || py < oy || px >= ox + ow || py >= oy + oh {
		return false
	}
	sx^ = (px - ox) / ow * 1280
	sy^ = (py - oy) / oh * 720
	return true
}