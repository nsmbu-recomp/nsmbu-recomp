package host

import "core:c"
import "core:c/libc"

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
