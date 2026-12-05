package host

import "core:c"
import "core:c/libc"

@(export)
report_vk_version :: proc(v: c.uint32_t, out: [^]u8, cap: c.size_t, mode: ^c.int) {
	if mode == nil {
		return
	}
	mode^ = 2
	if out == nil || cap < 8 {
		return
	}
	word := u32(v)
	wrote := libc.snprintf(out, cap, "%u.%u.%u", c.uint((word >> 22) & 0x7f), c.uint((word >> 12) & 0x3ff), c.uint(word & 0xfff))
	if wrote < 0 || int(wrote) >= int(cap) {
		return
	}
	mode^ = 1
}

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

pretty_prefix :: proc(text: [^]u8, at, n: int) -> bool {
	key := "PRETTY_NAME="
	if n < 12 {
		return false
	}
	for i in 0 ..< 12 {
		if text[at + i] != key[i] {
			return false
		}
	}
	return true
}

@(export)
report_pretty_name :: proc(text: [^]u8, n: c.size_t, out: [^]u8, cap: c.size_t, mode: ^c.int) {
	if mode == nil {
		return
	}
	mode^ = 2
	if out == nil || cap < 1 {
		return
	}
	out[0] = 0
	nn := int(n)
	if text == nil || nn <= 0 {
		mode^ = 1
		return
	}
	pos := 0
	for pos < nn {
		end := pos
		for end < nn && text[end] != '\n' {
			end += 1
		}
		line_n := end - pos
		if pretty_prefix(text, pos, line_n) {
			vn := line_n - 12
			if vn > 4095 {
				return
			}
			raw: [4096]u8
			for i in 0 ..< vn {
				raw[i] = text[pos + 12 + i]
			}
			for vn > 0 && (raw[vn - 1] == '\r' || raw[vn - 1] == ' ') {
				vn -= 1
			}
			if vn >= 2 && (raw[0] == '"' || raw[0] == '\'') && raw[vn - 1] == raw[0] {
				q := raw[0]
				built: [4096]u8
				k := 0
				i := 1
				for i + 1 < vn {
					if q == '"' && raw[i] == '\\' && i + 2 < vn {
						i += 1
					}
					if k >= 4095 {
						return
					}
					built[k] = raw[i]
					k += 1
					i += 1
				}
				if k + 1 > int(cap) {
					return
				}
				for j in 0 ..< k {
					out[j] = built[j]
				}
				out[k] = 0
				mode^ = 1
				return
			}
			if vn + 1 > int(cap) {
				return
			}
			for j in 0 ..< vn {
				out[j] = raw[j]
			}
			out[vn] = 0
			mode^ = 1
			return
		}
		pos = end + 1
	}
	mode^ = 1
}

@(export)
report_windows_name :: proc(major, minor, build: c.uint32_t, display: cstring, ubr: c.uint32_t, out: [^]u8, cap: c.size_t, mode: ^c.int) {
	if mode == nil {
		return
	}
	mode^ = 2
	if out == nil || cap < 8 {
		return
	}
	label := "Windows 10"
	if major == 10 && minor == 0 {
		if build >= 22000 {
			label = "Windows 11"
		}
	}
	show := display != nil && libc.strlen(display) > 0
	wrote := c.int(0)
	if major == 10 && minor == 0 {
		if show && ubr != 0 {
			wrote = libc.snprintf(out, cap, "%s %s (build %u.%u)", cast(cstring)raw_data(label), display, c.uint(build), c.uint(ubr))
		} else if show {
			wrote = libc.snprintf(out, cap, "%s %s (build %u)", cast(cstring)raw_data(label), display, c.uint(build))
		} else if ubr != 0 {
			wrote = libc.snprintf(out, cap, "%s (build %u.%u)", cast(cstring)raw_data(label), c.uint(build), c.uint(ubr))
		} else {
			wrote = libc.snprintf(out, cap, "%s (build %u)", cast(cstring)raw_data(label), c.uint(build))
		}
	} else if show && ubr != 0 {
		wrote = libc.snprintf(out, cap, "Windows %u.%u %s (build %u.%u)", c.uint(major), c.uint(minor), display, c.uint(build), c.uint(ubr))
	} else if show {
		wrote = libc.snprintf(out, cap, "Windows %u.%u %s (build %u)", c.uint(major), c.uint(minor), display, c.uint(build))
	} else if ubr != 0 {
		wrote = libc.snprintf(out, cap, "Windows %u.%u (build %u.%u)", c.uint(major), c.uint(minor), c.uint(build), c.uint(ubr))
	} else {
		wrote = libc.snprintf(out, cap, "Windows %u.%u (build %u)", c.uint(major), c.uint(minor), c.uint(build))
	}
	if wrote < 0 || int(wrote) >= int(cap) {
		return
	}
	mode^ = 1
}

@(export)
report_vulkan_gpu :: proc(device: cstring, vendor, driver, api: c.uint32_t, windows: c.int, out: [^]u8, cap: c.size_t, mode: ^c.int) {
	if mode == nil {
		return
	}
	mode^ = 2
	if out == nil || cap < 8 {
		return
	}
	drv: [64]u8
	drv_mode: c.int = 2
	report_driver_version(vendor, driver, windows, cast([^]u8)&drv[0], 64, &drv_mode)
	if drv_mode != 1 {
		return
	}
	word := u32(api)
	ver: [32]u8
	libc.snprintf(cast([^]u8)&ver[0], 32, "%u.%u.%u", c.uint((word >> 22) & 0x7f), c.uint((word >> 12) & 0x3ff), c.uint(word & 0xfff))
	fallback := "unknown GPU"
	name := cast(cstring)raw_data(fallback)
	if device != nil && libc.strlen(device) > 0 {
		name = device
	}
	wrote := libc.snprintf(out, cap, "%s, driver %s, Vulkan %s", name, cast(cstring)cast(rawptr)&drv[0], cast(cstring)cast(rawptr)&ver[0])
	if wrote < 0 || int(wrote) >= int(cap) {
		return
	}
	mode^ = 1
}

override_add :: proc(out: [^]u8, cap: int, at: ^int, line: [^]u8) -> bool {
	n := int(libc.strlen(cast(cstring)cast(rawptr)line))
	need := n
	if at^ > 0 {
		need += 1
	}
	if at^ + need + 1 > cap {
		return false
	}
	if at^ > 0 {
		out[at^] = '\n'
		at^ += 1
	}
	for i in 0 ..< n {
		out[at^ + i] = line[i]
	}
	at^ += n
	out[at^] = 0
	return true
}

@(export)
report_vulkan_overrides :: proc(names: [^]cstring, values: [^]cstring, cpu_count, total: c.int, out: [^]u8, cap: c.size_t, mode: ^c.int) {
	if mode == nil {
		return
	}
	mode^ = 2
	if out == nil || cap < 1 || names == nil || values == nil || cpu_count < 0 || total < cpu_count {
		return
	}
	out[0] = 0
	at := 0
	for i in 0 ..< int(total) {
		line: [256]u8
		wrote := c.int(0)
		if i < int(cpu_count) {
			if values[i] == nil {
				wrote = libc.snprintf(cast([^]u8)&line[0], 256, "%s unset", names[i])
			} else if libc.strcmp(values[i], "1") != 0 {
				wrote = libc.snprintf(cast([^]u8)&line[0], 256, "%s=%s", names[i], values[i])
			}
		} else if values[i] != nil && libc.atoi(values[i]) == 0 {
			wrote = libc.snprintf(cast([^]u8)&line[0], 256, "%s=%s", names[i], values[i])
		}
		if wrote < 0 || wrote >= 256 {
			return
		}
		if wrote > 0 && !override_add(out, int(cap), &at, cast([^]u8)&line[0]) {
			return
		}
	}
	mode^ = 1
}

format_add :: proc(out: [^]u8, cap: int, at: ^int, text: cstring) -> bool {
	if text == nil {
		return true
	}
	n := int(libc.strlen(text))
	if at^ + n + 1 > cap {
		return false
	}
	bytes := ([^]u8)(cast(uintptr)cast(rawptr)text)
	for i in 0 ..< n {
		out[at^ + i] = bytes[i]
	}
	at^ += n
	out[at^] = 0
	return true
}

format_lit :: proc(out: [^]u8, cap: int, at: ^int, text: string) -> bool {
	return format_add(out, cap, at, cast(cstring)raw_data(text))
}

@(export)
report_format :: proc(title, version, commit, os_name, gpu, renderer, host_name, fps, gyro: cstring, scale: c.double, buffer_cache: c.int, overrides: [^]cstring, override_count: c.int, out: [^]u8, cap: c.size_t, mode: ^c.int) {
	if mode == nil {
		return
	}
	mode^ = 2
	if out == nil || cap < 2 {
		return
	}
	out[0] = 0
	at := 0
	room := int(cap)
	scale_buf: [32]u8
	wrote := libc.snprintf(cast([^]u8)&scale_buf[0], 32, "%.1fx", scale)
	if wrote < 0 || wrote >= 32 {
		return
	}
	if !format_add(out, room, &at, title) || !format_lit(out, room, &at, " ") || !format_add(out, room, &at, version) || !format_lit(out, room, &at, " (") || !format_add(out, room, &at, commit) || !format_lit(out, room, &at, "), ") || !format_add(out, room, &at, os_name) {
		return
	}
	if gpu != nil && libc.strlen(gpu) > 0 {
		if !format_lit(out, room, &at, ", ") || !format_add(out, room, &at, gpu) {
			return
		}
	}
	if !format_lit(out, room, &at, "\nperformance report: renderer ") || !format_add(out, room, &at, renderer) || !format_lit(out, room, &at, ", host ") || !format_add(out, room, &at, host_name) || !format_lit(out, room, &at, ", ") || !format_add(out, room, &at, fps) || !format_lit(out, room, &at, ", internal scale ") || !format_add(out, room, &at, cast(cstring)cast(rawptr)&scale_buf[0]) {
		return
	}
	if buffer_cache >= 0 {
		cache := ", buffer cache off"
		if buffer_cache != 0 {
			cache = ", buffer cache on"
		}
		if !format_lit(out, room, &at, cache) {
			return
		}
	}
	if gyro != nil && libc.strlen(gyro) > 0 {
		if !format_lit(out, room, &at, ", gyro ") || !format_add(out, room, &at, gyro) {
			return
		}
	}
	if overrides != nil {
		for i in 0 ..< int(override_count) {
			lead := ", "
			if i == 0 {
				lead = "; overrides: "
			}
			if !format_lit(out, room, &at, lead) || !format_add(out, room, &at, overrides[i]) {
				return
			}
		}
	}
	if !format_lit(out, room, &at, "\n") {
		return
	}
	mode^ = 1
}
