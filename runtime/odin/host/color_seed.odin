package host

import "core:c"

@(export)
gfx_seed_new_color_target :: proc(
	for_rendering, is_depth: c.bool,
	slices: u32,
	is_2d, compressed: c.bool,
	guest_width, guest_height, tex_width, tex_height: u32,
) -> c.bool {
	sized := guest_width > 0 && guest_height > 0 && tex_width > 0 && tex_height > 0
	return c.bool(for_rendering && !is_depth && slices == 1 && is_2d && !compressed && sized)
}
