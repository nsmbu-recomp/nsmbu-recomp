package host

import "core:c"

@(export)
interp_cannon_guest_absent :: proc(addr: u32) -> c.bool {
	return addr < 0x10000
}