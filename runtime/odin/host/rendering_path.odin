package host

import "core:c"

@(export)
gfx_choose_rendering_path :: proc(
	api: u32,
	core: c.bool,
	khr: c.bool,
	vendor: u32,
	driver: u32,
	windows: c.bool,
	force: cstring,
	path_out: ^u32,
	reason_out: ^c.int,
) {
	if path_out == nil || reason_out == nil {
		return
	}
	if api < 0x00401000 {
		path_out^ = 0
		reason_out^ = 0
		return
	}
	force_on := cstring_eq_lit(force, "1")
	force_off := cstring_eq_lit(force, "0")
	if force_on {
		path_out^ = 3
		reason_out^ = 1
		return
	}
	if !force_off && vendor == 0x8086 && bool(windows) && driver < 1659784 {
		path_out^ = 3
		reason_out^ = 2
		return
	}
	if api >= 0x00403000 && core {
		path_out^ = 1
		if force_off {
			reason_out^ = 3
		} else {
			reason_out^ = 4
		}
		return
	}
	if khr {
		path_out^ = 2
		if force_off {
			reason_out^ = 5
		} else {
			reason_out^ = 6
		}
		return
	}
	if force_off {
		path_out^ = 0
		reason_out^ = 7
		return
	}
	path_out^ = 3
	reason_out^ = 8
}