package host

import "core:c"
import "core:math"

known_fill :: proc(name: [^]u8, n: int) -> bool {
	names := [?]string{
		"PF_PauseTV_00", "PF_PauseDRC_00", "BootBase_00", "BootDeco_00",
		"P_Base_00", "P_Base_01", "PF_BG_00", "P_BG_00", "W_BG_00",
		"P_NoDataBG_00", "P_Dark_00", "P_Dark_01", "P_Light_00", "P_Light_01",
		"P_Wave00", "P_Wave_01", "P_OpeningPic_00", "W_Wipe_00",
		"P_BgPattern_00", "W_Shutter_00", "W_FadeWipe_00", "W_FadeWipe_01", "P_FadeWipe_00",
	}
	if n <= 0 || name == nil {
		return false
	}
	for s in names {
		if len(s) != n {
			continue
		}
		bytes := ([^]u8)(raw_data(s))
		same := true
		for i in 0 ..< n {
			if bytes[i] != name[i] {
				same = false
				break
			}
		}
		if same {
			return true
		}
	}
	return false
}

@(export)
aspect_pane_fill :: proc(name: [^]u8, n: c.int, leaf: c.bool, x, y, w, h: f32, out: ^c.bool) {
	if out == nil {
		return
	}
	if leaf != true || !known_fill(name, int(n)) {
		out^ = false
		return
	}
	ax := x
	if ax < 0 {
		ax = -ax
	}
	ay := y
	if ay < 0 {
		ay = -ay
	}
	out^ = c.bool(ax < 8 && ay < 8 && w >= 1270 && h >= 710)
}

@(export)
aspect_pane_transform :: proc(role: c.int, x, y, sx, sy, kx, ky: f32, ox, oy, osx, osy: ^f32) {
	if ox == nil || oy == nil || osx == nil || osy == nil {
		return
	}
	ox^ = x
	oy^ = y
	osx^ = sx
	osy^ = sy
	if role == 1 {
		osx^ = sx * kx
		osy^ = sy * ky
	}
	if role == 3 {
		ox^ = x * kx
		oy^ = y * ky
	}
	if role == 2 {
		if x <= -300 {
			ox^ -= 640 * (kx - 1)
		}
		if x >= 300 {
			ox^ += 640 * (kx - 1)
		}
		if y <= -200 {
			oy^ -= 360 * (ky - 1)
		}
		if y >= 200 {
			oy^ += 360 * (ky - 1)
		}
	}
}

@(export)
aspect_pane_clip :: proc(w, h: c.uint32_t, kx, ky: f32, x, y, ex, ey: ^c.uint32_t) {
	if x == nil || y == nil || ex == nil || ey == nil {
		return
	}
	if kx == 1 && ky == 1 {
		return
	}
	left := c.uint32_t(math.ceil(f64((f32(w) - f32(w) / kx) * 0.5 - 0.01)))
	top := c.uint32_t(math.ceil(f64((f32(h) - f32(h) / ky) * 0.5 - 0.01)))
	if x^ < left {
		x^ = left
	}
	if y^ < top {
		y^ = top
	}
	right := w - left
	bottom := h - top
	if ex^ > right {
		ex^ = right
	}
	if ey^ > bottom {
		ey^ = bottom
	}
}

@(export)
aspect_pane_parked :: proc(x, y: f32, out: ^c.bool) {
	if out == nil {
		return
	}
	ax := x
	if ax < 0 {
		ax = -ax
	}
	ay := y
	if ay < 0 {
		ay = -ay
	}
	out^ = c.bool(ax > 672 || ay > 392)
}

name_eq :: proc(name: [^]u8, n: int, s: string) -> bool {
	if name == nil || n != len(s) {
		return false
	}
	bytes := ([^]u8)(raw_data(s))
	for i in 0 ..< n {
		if bytes[i] != name[i] {
			return false
		}
	}
	return true
}

@(export)
aspect_pane_projected :: proc(name: [^]u8, n: c.int, out: ^c.bool) {
	if out == nil {
		return
	}
	count := int(n)
	out^ = c.bool(name_eq(name, count, "N_EnemyHP_00") || name_eq(name, count, "T_CommandA_00") ||
		name_eq(name, count, "P_SetSeatASpecial_00"))
}

@(export)
aspect_pane_edge :: proc(name: [^]u8, n: c.int, out: ^c.bool) {
	if out == nil {
		return
	}
	names := [?]string{
		"N_L_00", "N_R_00",
		"P_ArrowL_00", "P_ArrowR_00", "P_ArrowT_00", "P_ArrowU_00",
		"N_ZankiAll_00", "N_Coin_00", "N_TimerScore_00", "N_Scroll_00",
		"N_Free_00", "N_VSPlayer_00", "N_FreeZanki_00",
	}
	count := int(n)
	for s in names {
		if name_eq(name, count, s) {
			out^ = true
			return
		}
	}
	out^ = false
}
