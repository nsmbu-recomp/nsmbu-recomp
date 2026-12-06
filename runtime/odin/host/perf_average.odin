package host

import "core:c"

@(export)
perf_graph_ms :: proc(times: [^]f64, ms: [^]f32, start, count, point: c.int, now: f64, out: ^f32) {
	if out != nil {
		out^ = 0
	}
	if out == nil || times == nil || ms == nil || count < 0 || count > 512 || start < 0 || start >= 512 {
		return
	}
	if point < 0 || point >= 120 || count == 0 {
		return
	}
	step := 2.0 / 120.0
	t0 := now - 2.0 + f64(point) * step
	t1 := t0 + step
	peak: f32 = 0
	for n in 0 ..< int(count) {
		i := (int(start) + n) % 512
		if times[i] >= t0 && times[i] < t1 && ms[i] > peak {
			peak = ms[i]
		}
	}
	out^ = peak
}

@(export)
perf_line_ms :: proc(line: [^]f32, line_i, point: c.int, out: ^f32) {
	if out != nil {
		out^ = 0
	}
	if out == nil || line == nil || line_i < 0 || line_i >= 120 {
		return
	}
	if point < 0 || point >= 120 {
		return
	}
	out^ = line[(int(line_i) + int(point)) % 120]
}
