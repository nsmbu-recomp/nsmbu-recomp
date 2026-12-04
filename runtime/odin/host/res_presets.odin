package host

import "core:math"

k_res_scale_min :: 0.5
k_res_scale_max :: 4.0

k_res_presets :: [6]f32{0.5, 0.75, 1.0, 1.5, 2.0, 3.0}

@(export)
gfx_clamp_res_scale :: proc(f: f32) -> f32 {
	v := f
	if math.is_nan(v) || math.is_inf(v) || v <= 0 {
		v = 1.0
	}
	if v < k_res_scale_min {
		return k_res_scale_min
	}
	if v > k_res_scale_max {
		return k_res_scale_max
	}
	return v
}

@(export)
gfx_next_res_preset :: proc(cur: f32) -> f32 {
	for scale in k_res_presets {
		if cur < scale - 0.01 {
			return scale
		}
	}
	return k_res_presets[0]
}
