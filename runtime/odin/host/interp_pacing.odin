package host

import "core:c"
import "core:c/libc"

@(export)
interp_lerp_f :: proc(a, b, t: f32) -> f32 {
	if t == 0.5 {
		return 0.5 * (a + b)
	}
	return (1.0 - t) * a + t * b
}

@(export)
interp_lerp_s16 :: proc(a, b: i16, t: f32) -> i16 {
	aa := a
	bb := b
	d := i16(i32(bb) - i32(aa))
	if t == 0.5 {
		return i16(i32(aa) + i32(d) / 2)
	}
	return i16(i32(aa) + c.int(libc.lroundf(f32(i32(d)) * t)))
}

@(export)
interp_lerp_u8 :: proc(a, b: u8, t: f32) -> u8 {
	if t == 0.5 {
		return u8((i32(a) + i32(b) + 1) / 2)
	}
	return u8(c.int(libc.lroundf(f32(i32(a)) + f32(i32(b) - i32(a)) * t)))
}

@(export)
interp_slerp_weights :: proc(cosang, t: f32, wa_out, wb_out: ^f32) {
	if t == 0.5 {
		if wa_out != nil {
			wa_out^ = 1.0
		}
		if wb_out != nil {
			wb_out^ = 1.0
		}
		return
	}
	clamped := cosang
	if clamped > 1.0 {
		clamped = 1.0
	}
	if clamped < -1.0 {
		clamped = -1.0
	}
	ang := libc.acosf(clamped)
	if ang > 1e-4 {
		s := libc.sinf(ang)
		if wa_out != nil {
			wa_out^ = libc.sinf((1.0 - t) * ang) / s
		}
		if wb_out != nil {
			wb_out^ = libc.sinf(t * ang) / s
		}
	} else {
		if wa_out != nil {
			wa_out^ = 1.0 - t
		}
		if wb_out != nil {
			wb_out^ = t
		}
	}
}

@(export)
interp_clamp_custom_fps :: proc(f: c.int) -> c.int {
	if f < 60 { return 60 }
	if f > 1000 { return 1000 }
	return f
}

@(export)
interp_valid_fps :: proc(f: c.int) -> c.int {
	if f <= 0 { return 60 }
	rates := [6]c.int{30, 60, 120, 144, 165, 240}
	best := c.int(60)
	best_d := best - f
	if best_d < 0 { best_d = -best_d }
	for rate in rates {
		d := rate - f
		if d < 0 { d = -d }
		if d < best_d {
			best = rate
			best_d = d
		}
	}
	return best
}

@(export)
interp_cap_fps :: proc(fps, hz: c.int, vsync: c.bool) -> c.int {
	fp := interp_valid_fps(fps)
	if !vsync || hz <= 0 {
		return fp
	}
	rates := [6]c.int{30, 60, 120, 144, 165, 240}
	shown := rates[0]
	for rate in rates {
		if rate <= hz + 2 {
			shown = rate
		}
	}
	if fp < shown {
		return fp
	}
	return shown
}

@(export)
interp_even_pacing_enabled :: proc(android: c.bool, env_value: cstring) -> c.bool {
	if env_value == nil {
		return c.bool(android)
	}
	return c.bool(libc.atoi(env_value) != 0)
}

@(export)
interp_present_period_ns :: proc(present_cap: c.int) -> i64 {
	cap := present_cap
	if cap < 1 { cap = 1 }
	half := cap / 2
	return (1_000_000_000 + i64(half)) / i64(cap)
}

@(export)
interp_clamp_dt_ns :: proc(dt_ns: i64) -> i64 {
	if dt_ns < 0 { return 0 }
	if dt_ns > 100_000_000 { return 100_000_000 }
	return dt_ns
}

@(export)
interp_blend_t :: proc(acc_ns: i64) -> f32 {
	logic_step_ns := i64(1_000_000_000 / 60)
	if acc_ns <= 0 { return 0 }
	if acc_ns >= logic_step_ns { return 1 }
	return f32(f64(acc_ns) / f64(logic_step_ns))
}

@(export)
interp_present_t :: proc(logic_steps: c.int, open_t: f32) -> f32 {
	if logic_steps > 0 { return 1 }
	return open_t
}

@(export)
interp_present_sample_t :: proc(logic_step: c.bool, hold_t: f32) -> f32 {
	if logic_step { return 1 }
	if hold_t < 0 { return 0 }
	if hold_t > 1 { return 1 }
	return hold_t
}

@(export)
interp_camera_shift :: proc(valid, cur_valid: c.bool, stored_step, logic_steps: u64, cut: c.bool) -> c.int {
	if valid && stored_step == logic_steps { return 0 }
	if valid && cur_valid && stored_step + 1 == logic_steps && !cut { return 1 }
	return 2
}

@(export)
interp_logic_step_budget :: proc(frames_queued, max_steps: c.int) -> c.int {
	if frames_queued > 0 { return 1 }
	return max(1, max_steps)
}

@(export)
interp_present_granule :: proc(present_cap: c.int) -> c.int {
	cap := present_cap
	if cap < 1 { cap = 1 }
	if cap <= 60 { return 4 }
	n := 4 * 60 + cap / 2
	r := n / cap
	if r < 1 { r = 1 }
	return c.int(r)
}

@(export)
interp_skip_extra_course_draw :: proc(hold, course_play: c.bool, frames_queued: c.int) -> c.bool {
	return c.bool(hold && course_play && frames_queued > 1)
}

@(export)
interp_skip_settled_map_draw :: proc(previous_calc_was_hold, interpolating, course_play: c.bool) -> c.bool {
	return c.bool(previous_calc_was_hold && interpolating && !course_play)
}

@(export)
interp_shed_slot_ns :: proc(chosen_fps: c.int) -> i64 {
	if chosen_fps <= 60 { return 0 }
	return interp_present_period_ns(60)
}

@(export)
interp_repeat_period_ns :: proc(course_play: c.bool, output_fps: c.int) -> i64 {
	_ = course_play
	_ = output_fps
	return 0
}

@(export)
interp_bunched_present_delay_ns :: proc(course_play: c.bool, output_fps: c.int, since_ns: i64) -> i64 {
	_ = course_play
	_ = output_fps
	_ = since_ns
	return 0
}

@(export)
interp_skip_bunched_present :: proc(course_play: c.bool, output_fps: c.int, since_ns: i64) -> c.bool {
	return c.bool(interp_bunched_present_delay_ns(course_play, output_fps, since_ns) > 0)
}

@(export)
interp_collapse_duplicate_vsync :: proc(presented_since_wake, wake_valid: c.bool, since_wake_ns: i64) -> c.bool {
	_ = since_wake_ns
	if presented_since_wake || !wake_valid {
		return false
	}
	return true
}

@(export)
interp_yield_blocked_draw_lock :: proc(course_setup: c.bool, wait_ns: i64) -> c.bool {
	if course_setup {
		return true
	}
	return c.bool(wait_ns >= 32_000_000)
}

@(export)
interp_absorb_late_wake :: proc(last_ns, now_ns, period_ns: i64) -> i64 {
	if period_ns <= 0 || now_ns <= last_ns {
		return last_ns
	}
	slots := (now_ns - last_ns) / period_ns
	return last_ns + slots * period_ns
}

@(export)
interp_pace_present :: proc(now_ns, last_swap_ns: i64, last_valid: c.bool, period_ns: i64, sleep_out, swap_out: ^i64) {
	swap_ns := now_ns
	sleep_ns := i64(0)
	if !last_valid || period_ns <= 0 || now_ns < 0 {
		if sleep_out != nil {
			sleep_out^ = sleep_ns
		}
		if swap_out != nil {
			swap_out^ = swap_ns
		}
		return
	}
	target := last_swap_ns + period_ns
	if now_ns < target {
		sleep_ns = target - now_ns
		swap_ns = target
	}
	if sleep_out != nil {
		sleep_out^ = sleep_ns
	}
	if swap_out != nil {
		swap_out^ = swap_ns
	}
}

@(export)
interp_align_swap :: proc(elapsed_ns, period_ns, offset_ns: i64, sleep_out, offset_out: ^i64) {
	sleep_ns := i64(0)
	out_offset := offset_ns
	if sleep_out != nil {
		sleep_out^ = sleep_ns
	}
	if offset_out != nil {
		offset_out^ = out_offset
	}
	if period_ns <= 0 || elapsed_ns < 0 || elapsed_ns > period_ns / 2 {
		return
	}
	offset_us := offset_ns / 1000
	want_us := elapsed_ns / 1000 + 1800
	if want_us > offset_us {
		offset_us = want_us
	}
	cap_us := (period_ns / 3) / 1000
	if offset_us < 1500 {
		offset_us = 1500
	}
	if cap_us > 0 && offset_us > cap_us {
		offset_us = cap_us
	}
	out_offset = offset_us * 1000
	elapsed_us := elapsed_ns / 1000
	if elapsed_us < offset_us {
		sleep_ns = (offset_us - elapsed_us) * 1000
	}
	if sleep_out != nil {
		sleep_out^ = sleep_ns
	}
	if offset_out != nil {
		offset_out^ = out_offset
	}
}

@(export)
interp_advance_accumulator :: proc(
	acc_ns, dt_ns: i64,
	interpolate: c.bool,
	max_steps: c.int,
	steps_out: ^c.int,
	t_out: ^f32,
	acc_out: ^i64,
) {
	logic_step_ns := i64(1_000_000_000 / 60)
	logic_steps := c.int(0)
	t := f32(1.0)
	acc := acc_ns
	if !interpolate {
		logic_steps = 1
		t = 1.0
		acc = 0
		if steps_out != nil {
			steps_out^ = logic_steps
		}
		if t_out != nil {
			t_out^ = t
		}
		if acc_out != nil {
			acc_out^ = acc
		}
		return
	}
	acc += interp_clamp_dt_ns(dt_ns)
	step_cap := max_steps
	if step_cap < 1 {
		step_cap = 1
	}
	for acc >= logic_step_ns && logic_steps < step_cap {
		acc -= logic_step_ns
		logic_steps += 1
	}
	t = interp_present_t(logic_steps, interp_blend_t(acc))
	if steps_out != nil {
		steps_out^ = logic_steps
	}
	if t_out != nil {
		t_out^ = t
	}
	if acc_out != nil {
		acc_out^ = acc
	}
}

@(export)
interp_pace_fps :: proc(output: c.int, blend, fast_forward: c.bool) -> c.int {
	if !blend && !fast_forward && output > 60 { return 60 }
	return output
}

@(export)
interp_wants_holds :: proc(uncapped, shed, blend, unlocked, rate_on: c.bool, paced_fps: c.int) -> c.bool {
	if uncapped || shed { return false }
	if unlocked { return c.bool(blend) }
	return c.bool(rate_on && paced_fps != 60)
}

@(export)
interp_keep_window :: proc(step, frame: i64, one_frame: c.bool) -> i64 {
	_ = frame
	if one_frame { return 2 * step }
	return step
}

@(export)
interp_wait_after_drop :: proc(one_frame: c.bool) -> c.bool {
	return c.bool(!one_frame)
}

@(export)
interp_one_frame_budget :: proc(step, frame: i64) -> i64 {
	return step + frame
}

@(export)
interp_logic_pass_elapsed :: proc(now, pass_start, step_start, logic_pass: i64) -> i64 {
	return max(now, pass_start + max(logic_pass, i64(0))) - step_start
}

@(export)
interp_skip_to :: proc(phase, n: c.int, elapsed, pass_in, budget: i64) -> c.int {
	pass := pass_in
	if pass < 1 { pass = 1 }
	hi := max(c.int(1), n - phase)
	raw := (budget - elapsed) / pass
	fit := max(i64(1), min(raw, i64(hi)))
	return n - c.int(fit)
}

@(export)
interp_slot_step_start :: proc(
	now, slot, frame, step: i64,
	wait: c.bool,
	window: i64,
	start_out: ^i64,
	how_out: ^c.int,
) {
	start := slot - frame
	limit := step
	if window > 0 { limit = window }
	if wait && now < start {
		if start_out != nil { start_out^ = start }
		if how_out != nil { how_out^ = 0 }
		return
	}
	if now - start < limit {
		if start_out != nil { start_out^ = start }
		if how_out != nil { how_out^ = 1 }
		return
	}
	if start_out != nil { start_out^ = now }
	if how_out != nil { how_out^ = 2 }
}
