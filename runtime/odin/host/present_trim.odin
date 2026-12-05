package host

import "core:c"
import "core:c/libc"
import "core:math"

@(private = "file")
present_clamp :: proc(v, lo, hi: c.int) -> c.int {
	if v < lo {
		return lo
	}
	if v > hi {
		return hi
	}
	return v
}

@(private = "file")
present_sort_ints :: proc(xs: []c.int) {
	n := len(xs)
	for i in 0 ..< n {
		for j in i + 1 ..< n {
			if xs[j] < xs[i] {
				xs[i], xs[j] = xs[j], xs[i]
			}
		}
	}
}

@(private = "file")
present_unique_ints :: proc(xs: []c.int) -> int {
	if len(xs) == 0 {
		return 0
	}
	w := 1
	for i in 1 ..< len(xs) {
		if xs[i] != xs[w - 1] {
			xs[w] = xs[i]
			w += 1
		}
	}
	return w
}

@(private = "file")
present_cell_covered :: proc(opaque: [^]c.int, opaque_count: c.int, x, y: c.int) -> bool {
	for i in 0 ..< opaque_count {
		off := i * 4
		rx0 := opaque[off + 0]
		ry0 := opaque[off + 1]
		rx1 := opaque[off + 2]
		ry1 := opaque[off + 3]
		if x >= rx0 && x < rx1 && y >= ry0 && y < ry1 {
			return true
		}
	}
	return false
}

@(export)
gfx_present_covers :: proc(
	opaque: [^]c.int,
	opaque_count: c.int,
	rx0, ry0, rx1, ry1: c.int,
	out: ^c.bool,
) {
	if out == nil {
		return
	}
	if opaque_count > 0 && opaque == nil {
		return
	}

	if rx1 <= rx0 || ry1 <= ry0 {
		out^ = true
		return
	}
	if opaque_count == 0 {
		out^ = false
		return
	}

	edge_cap := 2 + 2 * int(opaque_count)
	xs := ([^]c.int)(libc.malloc(c.size_t(edge_cap * size_of(c.int))))
	ys := ([^]c.int)(libc.malloc(c.size_t(edge_cap * size_of(c.int))))
	if xs == nil || ys == nil {
		if xs != nil {
			libc.free(rawptr(xs))
		}
		if ys != nil {
			libc.free(rawptr(ys))
		}
		out^ = false
		return
	}
	defer libc.free(rawptr(xs))
	defer libc.free(rawptr(ys))
	xs[0] = rx0
	xs[1] = rx1
	ys[0] = ry0
	ys[1] = ry1
	x_fill := 2
	y_fill := 2

	for i in 0 ..< opaque_count {
		off := int(i) * 4
		ox0 := opaque[off + 0]
		oy0 := opaque[off + 1]
		ox1 := opaque[off + 2]
		oy1 := opaque[off + 3]
		if ox1 <= ox0 || oy1 <= oy0 {
			continue
		}
		xs[x_fill] = present_clamp(ox0, rx0, rx1)
		xs[x_fill + 1] = present_clamp(ox1, rx0, rx1)
		ys[y_fill] = present_clamp(oy0, ry0, ry1)
		ys[y_fill + 1] = present_clamp(oy1, ry0, ry1)
		x_fill += 2
		y_fill += 2
	}

	present_sort_ints(xs[:x_fill])
	present_sort_ints(ys[:y_fill])
	xn := present_unique_ints(xs[:x_fill])
	yn := present_unique_ints(ys[:y_fill])

	for j in 0 ..< yn - 1 {
		y := ys[j]
		for i in 0 ..< xn - 1 {
			x := xs[i]
			if !present_cell_covered(opaque, opaque_count, x, y) {
				out^ = false
				return
			}
		}
	}

	out^ = true
}

@(export)
gfx_plain_params :: proc(aa: c.int, sharp, foot: f32, out: ^c.bool) {
	if out == nil {
		return
	}
	out^ = aa == 0 && sharp <= 1.0 && foot <= 1.25
}

@(private = "file")
present_pixels_zero :: proc(ox0, oy0, ox1, oy1: ^c.int) {
	ox0^ = 0
	oy0^ = 0
	ox1^ = 0
	oy1^ = 0
}

@(export)
gfx_present_pixels :: proc(
	x, y, w, h: f32,
	sx0, sy0, sx1, sy1: c.int,
	ox0, oy0, ox1, oy1: ^c.int,
) {
	if ox0 == nil || oy0 == nil || ox1 == nil || oy1 == nil {
		return
	}

	e :: f32(0.001)
	if !(w > 0) || !(h > 0) {
		present_pixels_zero(ox0, oy0, ox1, oy1)
		return
	}
	sum := x + y + w + h
	if math.is_nan(sum) || math.is_inf(sum) {
		present_pixels_zero(ox0, oy0, ox1, oy1)
		return
	}

	x0 := c.int(math.floor(f64(x - 0.5 + e))) + 1
	y0 := c.int(math.floor(f64(y - 0.5 + e))) + 1
	x1 := c.int(math.ceil(f64(x + w - 0.5 - e)))
	y1 := c.int(math.ceil(f64(y + h - 0.5 - e)))

	if x0 < sx0 {
		x0 = sx0
	}
	if y0 < sy0 {
		y0 = sy0
	}
	if x1 > sx1 {
		x1 = sx1
	}
	if y1 > sy1 {
		y1 = sy1
	}

	if x1 <= x0 || y1 <= y0 {
		present_pixels_zero(ox0, oy0, ox1, oy1)
		return
	}

	ox0^ = x0
	oy0^ = y0
	ox1^ = x1
	oy1^ = y1
}

@(export)
gfx_present_outer_pixels :: proc(
	x, y, w, h: f32,
	sx0, sy0, sx1, sy1: c.int,
	ox0, oy0, ox1, oy1: ^c.int,
) {
	if ox0 == nil || oy0 == nil || ox1 == nil || oy1 == nil {
		return
	}

	if !(w > 0) || !(h > 0) {
		present_pixels_zero(ox0, oy0, ox1, oy1)
		return
	}
	sum := x + y + w + h
	if math.is_nan(sum) || math.is_inf(sum) {
		present_pixels_zero(ox0, oy0, ox1, oy1)
		return
	}

	x0 := c.int(math.floor(f64(x))) - 1
	y0 := c.int(math.floor(f64(y))) - 1
	x1 := c.int(math.ceil(f64(x + w))) + 1
	y1 := c.int(math.ceil(f64(y + h))) + 1

	if x0 < sx0 {
		x0 = sx0
	}
	if y0 < sy0 {
		y0 = sy0
	}
	if x1 > sx1 {
		x1 = sx1
	}
	if y1 > sy1 {
		y1 = sy1
	}

	if x1 <= x0 || y1 <= y0 {
		present_pixels_zero(ox0, oy0, ox1, oy1)
		return
	}

	ox0^ = x0
	oy0^ = y0
	ox1^ = x1
	oy1^ = y1
}