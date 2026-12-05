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
