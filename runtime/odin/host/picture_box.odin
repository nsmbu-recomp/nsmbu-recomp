package host

import "core:c"
import "core:math"

@(export)
gfx_fit_picture :: proc(dw, dh, tw, th: f32, filter: c.int, scale, x, y, w, h: ^f32) {
	if scale == nil || x == nil || y == nil || w == nil || h == nil {
		return
	}
	s := dw / tw
	by_h := dh / th
	if by_h < s {
		s = by_h
	}
	if filter == 2 && s >= 1 {
		s = f32(math.floor(f64(s) + 0.001))
	}
	scale^ = s
	ww := f32(math.round(f64(tw * s)))
	hh := f32(math.round(f64(th * s)))
	w^ = ww
	h^ = hh
	x^ = f32(math.floor(f64((dw - ww) * 0.5)))
	y^ = f32(math.floor(f64((dh - hh) * 0.5)))
}

@(export)
gfx_tv_picture :: proc(dw, dh, tw, th: f32, stretch, match_window: c.bool, chosen: f32, filter: c.int, scale, x, y, w, h: ^f32) {
	if scale == nil || x == nil || y == nil || w == nil || h == nil {
		return
	}
	if stretch != true {
		gfx_fit_picture(dw, dh, tw, th, filter, scale, x, y, w, h)
		return
	}
	a := chosen
	if match_window == true && dw > 0 && dh > 0 {
		a = dw / dh
	}
	if !(a > 0.1) || !(th > 0) {
		gfx_fit_picture(dw, dh, tw, th, filter, scale, x, y, w, h)
		return
	}
	if dh > 0 {
		diff := dw / dh - a
		if diff < 0 {
			diff = -diff
		}
		if diff < 0.006 {
			scale^ = 1
			x^ = 0
			y^ = 0
			w^ = dw
			h^ = dh
			return
		}
	}
	gfx_fit_picture(dw, dh, a * th, th, filter, scale, x, y, w, h)
}
