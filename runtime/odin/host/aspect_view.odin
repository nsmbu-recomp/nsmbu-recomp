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

near_px :: proc(value, size: f32) -> bool {
	return math.abs(value - size) <= 1
}

@(export)
aspect_framebuffer_ortho :: proc(top, bottom, left, right: f32, out: ^c.bool) {
	if out == nil {
		return
	}
	w := math.abs(right - left)
	h := math.abs(top - bottom)
	hit :=
		(near_px(w, 1280) && near_px(h, 720)) ||
		(near_px(w, 640) && near_px(h, 360)) ||
		((near_px(w, 854) || near_px(w, 855)) && near_px(h, 480)) ||
		((near_px(w, 427) || near_px(w, 428)) && near_px(h, 240))
	out^ = c.bool(hit)
}

screen_scale_from :: proc(values: [^]f32, begin, count: c.int, width, height: f32) -> bool {
	if values == nil || count < 8 || width < 32 || height < 32 {
		return false
	}
	sx := f32(2) / width
	sy := f32(2) / height
	tx := f32(0.02) * sx
	i: c.int = 0
	for i + 6 < count {
		if math.abs(values[begin + i + 1]) > tx || math.abs(values[begin + i + 4]) > tx {
			i += 1
			continue
		}
		zx := values[begin + i] / sx
		zy := math.abs(values[begin + i + 5]) / sy
		if zx < 0.2 || zx > 5 {
			i += 1
			continue
		}
		if math.abs(zx - zy) <= f32(0.02) * zx {
			return true
		}
		i += 1
	}
	return false
}

@(export)
aspect_screen_ortho_scale :: proc(values: [^]f32, count: c.int, width, height: f32, out: ^c.bool) {
	if out == nil {
		return
	}
	out^ = c.bool(screen_scale_from(values, 0, count, width, height))
}

@(export)
aspect_screen_ortho_ranges :: proc(
	base: [^]f32,
	begin, end: [^]u32,
	count: c.int,
	width, height: f32,
	out: ^c.bool,
) {
	if out == nil {
		return
	}
	if base == nil || begin == nil || end == nil || count <= 0 {
		out^ = false
		return
	}
	n := count
	if n > 64 {
		n = 64
	}
	order: [64]c.int
	for i in 0 ..< n {
		order[i] = i
	}
	for i in 1 ..< n {
		j := i
		for j > 0 {
			a := order[j]
			b := order[j - 1]
			if begin[a] < begin[b] || (begin[a] == begin[b] && a < b) {
				order[j], order[j - 1] = order[j - 1], order[j]
				j -= 1
			} else {
				break
			}
		}
	}
	start := begin[order[0]]
	stop := end[order[0]]
	i: c.int = 1
	for i < n {
		next := begin[order[i]]
		next_end := end[order[i]]
		if next <= stop {
			if next_end > stop {
				stop = next_end
			}
		} else {
			if stop > start && screen_scale_from(base, c.int(start), c.int(stop - start), width, height) {
				out^ = true
				return
			}
			start = next
			stop = next_end
		}
		i += 1
	}
	out^ = c.bool(stop > start && screen_scale_from(base, c.int(start), c.int(stop - start), width, height))
}

clamp_cover :: proc(value: f64, limit: u32) -> u32 {
	v := value
	if v < 0 {
		v = 0
	}
	hi := f64(limit)
	if v > hi {
		v = hi
	}
	return u32(v)
}

@(export)
aspect_cover_min :: proc(value: f32, limit: u32, out: ^u32) {
	if out == nil {
		return
	}
	out^ = clamp_cover(math.floor(f64(value) + 0.001), limit)
}

@(export)
aspect_cover_max :: proc(value: f32, limit: u32, out: ^u32) {
	if out == nil {
		return
	}
	out^ = clamp_cover(math.ceil(f64(value) - 0.001), limit)
}

@(export)
aspect_center_framebuffer :: proc(wide_target, screen_ortho, cover: c.bool, out: ^c.bool) {
	if out == nil {
		return
	}
	out^ = c.bool(wide_target == true && screen_ortho == true && cover == false)
}

@(export)
aspect_scale_guest :: proc(
	values: [^]f32,
	count: c.int,
	guest_w, guest_h, kx, ky: f32,
	out: [^]f32,
) {
	if out == nil || values == nil || count <= 0 {
		return
	}
	for i in 0 ..< count {
		out[i] = values[i]
	}
	if guest_w < 32 || guest_h < 32 || (kx == 1 && ky == 1) {
		return
	}
	sx := f32(2) / guest_w
	sy := f32(2) / guest_h
	ax := f32(2) / (guest_w * kx)
	ay := f32(2) / (guest_h * ky)
	tx := f32(0.02) * sx
	ty := f32(0.02) * sy
	for i in 0 ..< count {
		v := out[i]
		a := math.abs(v)
		if math.abs(a - sx) <= tx && math.abs(a - ax) > tx {
			out[i] = v / kx
		} else if math.abs(a - sy) <= ty && math.abs(a - ay) > ty {
			out[i] = v / ky
		}
	}
}

@(export)
aspect_place_ortho :: proc(
	xo, xs, yo, ys, extent_w, extent_h, logical_w, logical_h, sx, sy, ax, ay: f32,
	center: c.bool,
	ox, oy, ow, oh, opx, opy, osx, osy: ^f32,
) {
	if ox == nil || oy == nil || ow == nil || oh == nil || opx == nil || opy == nil || osx == nil || osy == nil {
		return
	}
	scale_x := sx
	scale_y := sy
	if center == true && ax > 0 {
		scale_x = sx / ax
	}
	if center == true && ay > 0 {
		scale_y = sy / ay
	}
	pad_x: f32 = 0
	pad_y: f32 = 0
	if center == true {
		pad_x = (extent_w - logical_w * scale_x) * 0.5
		pad_y = (extent_h - logical_h * scale_y) * 0.5
	}
	ox^ = pad_x + (xo - xs) * scale_x
	oy^ = pad_y + (yo - ys) * scale_y
	ow^ = xs * 2 * scale_x
	oh^ = ys * 2 * scale_y
	opx^ = pad_x
	opy^ = pad_y
	osx^ = scale_x
	osy^ = scale_y
}
