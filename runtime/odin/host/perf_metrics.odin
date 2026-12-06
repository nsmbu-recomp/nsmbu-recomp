package host

import "core:c"
import "core:c/libc"

perf_put :: proc(out: [^]u8, cap: int, used: ^int, text: string) -> bool {
	if used^ + len(text) > cap {
		return false
	}
	raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(text))
	for i in 0 ..< len(text) {
		out[used^] = raw[i]
		used^ += 1
	}
	return true
}

perf_time :: proc(out: [^]u8, cap: int, used: ^int, count: c.uint, current, total: f64) -> bool {
	if count == 0 {
		return perf_put(out, cap, used, "n/a")
	}
	buf: [100]u8
	avg := total / f64(count)
	wrote := libc.snprintf(&buf[0], 100, "%.2f ms (avg %.2f)", current, avg)
	if wrote < 0 {
		return false
	}
	n := int(wrote)
	if n > 99 {
		n = 99
	}
	piece := string(buf[:n])
	return perf_put(out, cap, used, piece)
}

@(export)
perf_average :: proc(count: c.uint, total: f64, out: ^f64) {
	if out == nil {
		return
	}
	if count == 0 {
		out^ = -1
		return
	}
	out^ = total / f64(count)
}

@(export)
perf_format :: proc(game_count: c.uint, game_current, game_total: f64, render_count: c.uint, render_current, render_total: f64, gpu_count: c.uint, gpu_current, gpu_total: f64, shader_count: c.uint, shader_current, shader_total: f64, out: [^]u8, cap: c.int, out_n: ^c.int) {
	if out_n != nil {
		out_n^ = -1
	}
	if out == nil || out_n == nil || cap < 1 {
		return
	}
	limit := int(cap)
	used := 0
	if !perf_put(out, limit, &used, "Game CPU: ") || !perf_time(out, limit, &used, game_count, game_current, game_total) {
		return
	}
	if !perf_put(out, limit, &used, "\nRender CPU: ") || !perf_time(out, limit, &used, render_count, render_current, render_total) {
		return
	}
	if !perf_put(out, limit, &used, "\nGPU interval: ") || !perf_time(out, limit, &used, gpu_count, gpu_current, gpu_total) {
		return
	}
	if !perf_put(out, limit, &used, "\nShader recomp: ") || !perf_time(out, limit, &used, shader_count, shader_current, shader_total) {
		return
	}
	if !perf_put(out, limit, &used, "\n") {
		return
	}
	out_n^ = c.int(used)
}
