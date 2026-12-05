package host

import "core:c"

abs_f :: proc(v: f32) -> f32 {
	if v < 0 {
		return -v
	}
	return v
}

ui_scale :: proc(values: [^]f32, count: int, width, height: f32) -> bool {
	if values == nil || !(width >= 32 && height >= 32) || count < 8 {
		return false
	}
	sx := 2 / width
	sy := 2 / height
	tx := 0.02 * sx
	ty := 0.02 * sy
	for i := 0; i + 6 < count; i += 1 {
		if abs_f(values[i] - sx) > tx || abs_f(values[i + 1]) > tx {
			continue
		}
		if abs_f(values[i + 4]) <= tx && abs_f(values[i + 5] - sy) <= ty {
			return true
		}
	}
	return false
}

ui_vec2 :: proc(values: [^]f32, count: int, width, height: f32) -> bool {
	if values == nil || !(width >= 32 && height >= 32) || count < 2 {
		return false
	}
	sx := 2 / width
	sy := 2 / height
	tx := 0.02 * sx
	ty := 0.02 * sy
	for i := 0; i + 1 < count; i += 1 {
		if abs_f(values[i] - sx) > tx || abs_f(values[i + 1] - sy) > ty {
			continue
		}
		return true
	}
	return false
}

ui_packed :: proc(values: [^]f32, count: int, width, height: f32) -> bool {
	if values == nil || !(width >= 32 && height >= 32) || count < 7 {
		return false
	}
	sx := 2 / width
	sy := 2 / height
	tx := 0.02 * sx
	ty := 0.02 * sy
	for i := 0; i + 6 < count; i += 1 {
		if abs_f(values[i] - sx) > tx || abs_f(values[i + 5] - sy) > ty {
			continue
		}
		if abs_f(values[i + 2]) > tx || abs_f(values[i + 3]) > tx || abs_f(values[i + 4]) > tx {
			continue
		}
		if abs_f(values[i + 1]) > 1 + tx || abs_f(values[i + 6]) > 1 + ty {
			continue
		}
		return true
	}
	return false
}

@(export)
aspect_ui_screen_matrix :: proc(values: [^]f32, count: c.int, width, height: f32, out: ^c.bool) {
	if out == nil {
		return
	}
	n := int(count)
	out^ = c.bool(ui_scale(values, n, width, height) || ui_vec2(values, n, width, height) ||
		ui_packed(values, n, width, height))
}
