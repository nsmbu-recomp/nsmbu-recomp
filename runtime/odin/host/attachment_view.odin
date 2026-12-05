package host

import "core:c"

cstring_eq_lit :: proc(s: cstring, lit: string) -> bool {
	if s == nil {
		return false
	}
	b := ([^]u8)(s)
	for i in 0 ..< len(lit) {
		if b[i] == 0 {
			return false
		}
		if b[i] != lit[i] {
			return false
		}
	}
	return b[len(lit)] == 0
}

@(export)
gfx_attachment_view_usage_wanted :: proc(vendor_id: u32, env: cstring) -> c.bool {
	if env != nil {
		if cstring_eq_lit(env, "1") {
			return true
		}
		if cstring_eq_lit(env, "0") {
			return false
		}
	}
	return c.bool(vendor_id == 0x8086)
}

@(export)
gfx_attachment_view_usage :: proc(image_usage: u32, depth: c.bool) -> u32 {
	if depth {
		return image_usage & 0x20
	}
	return image_usage & 0x10
}