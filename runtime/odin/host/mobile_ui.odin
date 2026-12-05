package host

import "core:c"
import "core:math"

@(export)
mobile_desktop_scale :: proc(density: f32, window_height: f32, out: ^f32) {
	if out == nil {
		return
	}
	m := density
	if 1 > m {
		m = 1
	}
	h := window_height / 820
	if h > m {
		m = h
	}
	out^ = m
}

finite :: proc(v: f32) -> bool {
	return !math.is_nan(v) && !math.is_inf(v)
}

bound :: proc(v, lo, hi: f32) -> f32 {
	if v < lo {
		return lo
	}
	if v > hi {
		return hi
	}
	return v
}

dpi_of :: proc(dpi, density: f32) -> f32 {
	if finite(dpi) && dpi >= 72 && dpi <= 1000 {
		return dpi
	}
	d := density
	if !finite(d) {
		d = 1
	}
	return 160 * bound(d, 1, 6)
}

phone_screen :: proc(width, height, dpi: f32) -> bool {
	lo := width
	hi := height
	if height < width {
		lo = height
		hi = width
	}
	if !(lo > 0) || !(dpi > 0) {
		return false
	}
	diag := math.sqrt(f64(width) * f64(width) + f64(height) * f64(height))
	return hi / lo >= 1.9 && f32(diag) / dpi <= 7.5
}

@(export)
mobile_layout :: proc(dpi, density: f32, preset: c.int, width, height: f32, scale, pad_y: ^f32, phone: ^c.int) {
	if scale == nil || pad_y == nil || phone == nil {
		return
	}
	d := dpi_of(dpi, density)
	is_phone := phone_screen(width, height, d)
	pad: f32 = 16
	if is_phone {
		pad = 21
	}
	mm: f32 = 8
	if preset == 1 {
		mm = 7
	} else if preset == 3 {
		mm = 9
	} else if preset == 2 {
		mm = 8
	} else if is_phone {
		mm = 7.62
	}
	control := 17 + 2 * pad
	scale^ = bound(d * mm / (25.4 * control), 1, 12)
	pad_y^ = pad
	if is_phone {
		phone^ = 1
	} else {
		phone^ = 0
	}
}

@(export)
mobile_android_settings :: proc(dpi, density, width, height: f32, scale, pad_y: ^f32, phone: ^c.int) {
	if scale == nil || pad_y == nil || phone == nil {
		return
	}
	d := dpi_of(dpi, density)
	is_phone := phone_screen(width, height, d)
	pad: f32 = 21
	control := 17 + 2 * pad
	s := bound(d * 11 / (25.4 * control), 1, 12)
	s = bound(s * 1.15, 1, 12)
	scale^ = s
	pad_y^ = pad
	if is_phone {
		phone^ = 1
	} else {
		phone^ = 0
	}
}
