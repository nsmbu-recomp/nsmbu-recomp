package host

import "core:c"

@(export)
gfx_derive_dependency :: proc(
	write_stage, read_stages, write_access, visible_stages, visible_access: u32,
	stage, access: u32,
	layout_change: c.bool,
	needed: ^c.bool,
	source, destination, source_access, destination_access: ^u32,
	out_write_stage, out_read_stages, out_write_access, out_visible_stages, out_visible_access: ^u32,
) {
	if needed == nil ||
	   source == nil ||
	   destination == nil ||
	   source_access == nil ||
	   destination_access == nil ||
	   out_write_stage == nil ||
	   out_read_stages == nil ||
	   out_write_access == nil ||
	   out_visible_stages == nil ||
	   out_visible_access == nil {
		return
	}

	RESOURCE_WRITES :: u32(0x40 | 0x100 | 0x400 | 0x1000 | 0x4000 | 0x10000)
	TOP_OF_PIPE :: u32(1)
	BOTTOM_OF_PIPE :: u32(0x2000)

	writes := access & RESOURCE_WRITES
	covered := (visible_stages & stage) == stage && visible_access == access

	needed_val :=
		layout_change ||
		(writes != 0 && (write_stage != 0 || read_stages != 0)) ||
		(write_stage != 0 && !covered)

	source_val := write_stage | ((writes != 0 || layout_change) ? read_stages : u32(0))
	if source_val == 0 {
		source_val = TOP_OF_PIPE
	}
	destination_val: u32
	if stage != 0 {
		destination_val = stage
	} else {
		destination_val = BOTTOM_OF_PIPE
	}

	needed^ = c.bool(needed_val)
	source^ = source_val
	destination^ = destination_val
	source_access^ = write_access
	destination_access^ = access

	ws, rs, wa, vs, va := write_stage, read_stages, write_access, visible_stages, visible_access

	if layout_change {
		rs = 0
		ws |= destination_val
		vs = stage
		va = access
	}
	if writes != 0 {
		ws = stage
		wa = writes
		rs = 0
		vs = 0
		va = 0
	} else {
		rs |= stage
		if needed_val {
			if va != access {
				vs = 0
			}
			vs |= stage
			va = access
		}
	}

	out_write_stage^ = ws
	out_read_stages^ = rs
	out_write_access^ = wa
	out_visible_stages^ = vs
	out_visible_access^ = va
}