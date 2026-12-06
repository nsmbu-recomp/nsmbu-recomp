package host

import "core:c"
import "core:c/libc"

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

@(export)
perf_history_compute :: proc(times: [^]f64, ms: [^]f32, logic: [^]u32, start, count: c.int, now: f64, avg, worst, fps, low1: ^f32, logic_rate: ^f64) {
	if avg != nil {
		avg^ = 0
	}
	if worst != nil {
		worst^ = 0
	}
	if fps != nil {
		fps^ = 0
	}
	if low1 != nil {
		low1^ = 0
	}
	if logic_rate != nil {
		logic_rate^ = 0
	}
	if avg == nil || worst == nil || fps == nil || low1 == nil || logic_rate == nil || times == nil || ms == nil || logic == nil {
		return
	}
	if count <= 0 || start < 0 || start >= 512 || count > 512 {
		return
	}
	min_t := now - 2.0
	sum: f64 = 0
	logic_sum: u64 = 0
	frames := 0
	scratch: [512]f32
	first_t: f64 = 0
	last_t: f64 = 0
	first_logic: u32 = 0
	peak: f32 = 0
	for n in 0 ..< int(count) {
		i := (int(start) + n) % 512
		if times[i] < min_t {
			continue
		}
		if frames == 0 {
			first_t = times[i]
			first_logic = logic[i]
		}
		last_t = times[i]
		sum += f64(ms[i])
		if peak < ms[i] {
			peak = ms[i]
		}
		logic_sum += u64(logic[i])
		scratch[frames] = ms[i]
		frames += 1
	}
	if frames == 0 {
		return
	}
	worst^ = peak
	avg^ = f32(sum / f64(frames))
	span := last_t - first_t
	if frames >= 2 && span > 1e-6 {
		fps^ = f32(f64(frames - 1) / span)
		logic_rate^ = f64(logic_sum - u64(first_logic)) / span
	}
	sorted: [512]f32
	m := 0
	for i in 0 ..< frames {
		if scratch[i] > 0 {
			sorted[m] = scratch[i]
			m += 1
		}
	}
	if m == 0 {
		return
	}
	for i in 1 ..< m {
		value := sorted[i]
		j := i
		for j > 0 && sorted[j - 1] > value {
			sorted[j] = sorted[j - 1]
			j -= 1
		}
		sorted[j] = value
	}
	idx := int(libc.ceilf(f32(m) * 0.99)) - 1
	if idx < 0 {
		idx = 0
	}
	p99 := sorted[idx]
	if p99 > 0 {
		low1^ = f32(1000) / p99
	}
}
