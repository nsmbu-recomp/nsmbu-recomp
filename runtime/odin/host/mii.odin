package host

import "core:c"

@(export)
interp_mii_model_draw_ready :: proc(central, program: u32) -> c.bool {
	return central != 0 && program != 0
}