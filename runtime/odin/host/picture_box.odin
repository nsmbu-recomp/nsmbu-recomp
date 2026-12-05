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
