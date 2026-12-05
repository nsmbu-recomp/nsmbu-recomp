package host

import "core:c"

@(export)
interp_area_camera_layers_ready :: proc(count, tv, drc: u32) -> c.bool {
	if count <= 0x17 {
		return false
	}
	return tv != 0 && drc != 0
}