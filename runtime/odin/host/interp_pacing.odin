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
