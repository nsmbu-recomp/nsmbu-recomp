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
