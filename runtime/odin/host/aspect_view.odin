package host

import "core:c"
import "core:math"

@(export)
aspect_near_base :: proc(aspect: f32) -> c.bool {
	k_base := f32(16.0 / 9.0)
	return c.bool(math.abs(aspect - k_base) <= f32(0.01) * k_base)
}

@(export)
aspect_gamepad_target :: proc(width, height: u32) -> c.bool {
	w, h := u32(854), u32(480)
	for w >= 32 {
		if (width == w || width == w + 1) && height == h {
			return true
		}
		w >>= 1
		h >>= 1
	}
	return false
}

@(export)
aspect_factors :: proc(aspect: f32, kx, ky: ^f32) {
	k_base := f32(16.0 / 9.0)
	if aspect >= k_base {
		kx^ = aspect / k_base
		ky^ = 1.0
	} else {
		kx^ = 1.0
		ky^ = k_base / aspect
	}
}

@(export)
aspect_expand_ortho :: proc(top, bottom, left, right, aspect: f32, ot, ob, ol, orr: ^f32) {
	if ot == nil || ob == nil || ol == nil || orr == nil {
		return
	}
	k_base := f32(16.0 / 9.0)
	k_min_screen := f32(160.0)
	aw := math.abs(right - left)
	ah := math.abs(top - bottom)
	if !(aw > 1.0 && ah > 1.0) {
		ot^ = top
		ob^ = bottom
		ol^ = left
		orr^ = right
		return
	}
	framebuffer :=
		(math.abs(aw - 1280.0) <= 1.0 && math.abs(ah - 720.0) <= 1.0) ||
		(math.abs(aw - 640.0) <= 1.0 && math.abs(ah - 360.0) <= 1.0) ||
		((math.abs(aw - 854.0) <= 1.0 || math.abs(aw - 855.0) <= 1.0) && math.abs(ah - 480.0) <= 1.0) ||
		((math.abs(aw - 427.0) <= 1.0 || math.abs(aw - 428.0) <= 1.0) && math.abs(ah - 240.0) <= 1.0)
	if framebuffer {
		ot^ = top
		ob^ = bottom
		ol^ = left
		orr^ = right
		return
	}
	if math.abs(aw / ah - k_base) > f32(0.01) * k_base {
		ot^ = top
		ob^ = bottom
		ol^ = left
		orr^ = right
		return
	}
	if min(aw, ah) < k_min_screen {
		ot^ = top
		ob^ = bottom
		ol^ = left
		orr^ = right
		return
	}
	kx: f32
	ky: f32
	if aspect >= k_base {
		kx = aspect / k_base
		ky = 1.0
	} else {
		kx = 1.0
		ky = k_base / aspect
	}
	if kx == 1.0 && ky == 1.0 {
		ot^ = top
		ob^ = bottom
		ol^ = left
		orr^ = right
		return
	}
	cx := (left + right) * 0.5
	cy := (top + bottom) * 0.5
	ol^ = cx + (left - cx) * kx
	orr^ = cx + (right - cx) * kx
	ot^ = cy + (top - cy) * ky
	ob^ = cy + (bottom - cy) * ky
}

@(export)
aspect_expand_perspective :: proc(fovy, aspect, requested: f32, ofovy, oaspect: ^f32) {
	if ofovy == nil || oaspect == nil {
		return
	}
	k_base := f32(16.0 / 9.0)
	if !(fovy > 0.0) || !(math.abs(aspect - k_base) <= f32(0.01) * k_base) {
		ofovy^ = fovy
		oaspect^ = aspect
		return
	}
	kx: f32
	ky: f32
	if requested >= k_base {
		kx = requested / k_base
		ky = 1.0
	} else {
		kx = 1.0
		ky = k_base / requested
	}
	_ = kx
	out_fovy := fovy
	if ky != 1.0 {
		tan_half := f32(math.tan(f64(fovy * 0.5)))
		out_fovy = 2.0 * f32(math.atan(f64(tan_half * ky)))
	}
	ofovy^ = out_fovy
	oaspect^ = requested
}

@(export)
aspect_fullscreen_quad :: proc(values: [^]f32, count: c.int, width, height: f32, out: ^c.bool) {
	if out == nil {
		return
	}
	if values == nil || count < 4 || width < 32 || height < 32 {
		out^ = false
		return
	}
	wide := false
	inset := false
	i: c.int = 0
	for i + 3 < count {
		w := values[i]
		h := values[i + 1]
		x := values[i + 2]
		y := values[i + 3]
		is_rect :=
			w > 32 &&
			h > 16 &&
			w < 4000 &&
			h < 2000 &&
			math.abs(x) <= 2500 &&
			math.abs(y) <= 2500 &&
			!(w <= 255 && h <= 255 && x >= 0 && y >= 0 && x <= 255 && y <= 255)
		if is_rect {
			if w >= width * f32(0.85) && h >= 64 {
				wide = true
			} else {
				inset = true
			}
		}
		i += 4
	}
	if count >= 6 &&
	   math.abs(values[0] - width) < 8 &&
	   math.abs(values[1]) < 1 &&
	   math.abs(values[4]) < 1 &&
	   math.abs(values[5] - height) < 8 {
		wide = true
	}
	out^ = c.bool(wide && !inset)
}
