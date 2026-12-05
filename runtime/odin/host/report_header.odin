package host

import "core:c"
import "core:c/libc"

@(export)
report_driver_version :: proc(vendor, v: c.uint32_t, windows: c.int, out: [^]u8, cap: c.size_t, mode: ^c.int) {
	if mode == nil {
		return
	}
	mode^ = 2
	if out == nil || cap < 8 {
		return
	}
	word := u32(v)
	if vendor == 0x10DE {
		libc.snprintf(out, cap, "%u.%u.%u.%u", c.uint(word >> 22), c.uint((word >> 14) & 0xff), c.uint((word >> 6) & 0xff), c.uint(word & 0x3f))
	} else if vendor == 0x8086 && windows != 0 {
		libc.snprintf(out, cap, "%u.%u", c.uint(word >> 14), c.uint(word & 0x3fff))
	} else {
		libc.snprintf(out, cap, "%u.%u.%u", c.uint(word >> 22), c.uint((word >> 12) & 0x3ff), c.uint(word & 0xfff))
	}
	mode^ = 1
}
