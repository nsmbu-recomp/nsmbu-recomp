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
