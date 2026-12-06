package host

import "core:c"
import "core:c/libc"
import "core:math"
import "core:sys/posix"

telemetry_copy :: proc(dst: [^]u8, cap: int, text: cstring) -> int {
	if text == nil {
		if cap > 0 {
			dst[0] = 0
		}
		return 0
	}
	raw := ([^]u8)(cast(uintptr)cast(rawptr)text)
	n := 0
	for raw[n] != 0 {
		if n + 1 >= cap {
			return -1
		}
		dst[n] = raw[n]
		n += 1
	}
	if n < cap {
		dst[n] = 0
	}
	return n
}

telemetry_join :: proc(dst: [^]u8, cap: int, root, suffix: cstring) -> bool {
	n := telemetry_copy(dst, cap, root)
	if n < 0 {
		return false
	}
	if root != nil && n > 0 && dst[n - 1] != '/' {
		if n + 1 >= cap {
			return false
		}
		dst[n] = '/'
		n += 1
		dst[n] = 0
	}
	extra := telemetry_copy(&dst[n], cap - n, suffix)
	return extra >= 0
}

telemetry_has :: proc(text: [^]u8, key: string) -> bool {
	key_raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(key))
	if len(key) == 0 {
		return true
	}
	for at := 0; text[at] != 0; at += 1 {
		ok := true
		for i in 0 ..< len(key) {
			if text[at + i] == 0 || text[at + i] != key_raw[i] {
				ok = false
				break
			}
		}
		if ok {
			return true
		}
	}
	return false
}

telemetry_starts :: proc(text: [^]u8, key: string) -> bool {
	key_raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(key))
	for i in 0 ..< len(key) {
		if text[i] != key_raw[i] {
			return false
		}
	}
	return true
}

telemetry_number :: proc(path: cstring, value: ^f64) -> bool {
	file := libc.fopen(path, "r")
	if file == nil {
		return false
	}
	buf: [256]u8
	n := libc.fread(&buf[0], 1, 255, file)
	libc.fclose(file)
	if n < 0 || n >= 256 {
		return false
	}
	buf[n] = 0
	end: [^]u8
	value^ = libc.strtod(cstring(&buf[0]), &end)
	if cast(uintptr)end == cast(uintptr)&buf[0] {
		return false
	}
	return !math.is_nan(value^) && !math.is_inf(value^)
}

telemetry_token :: proc(text, dst: [^]u8, cap: int) -> bool {
	i := 0
	for text[i] == ' ' || text[i] == '\t' || text[i] == '\n' || text[i] == '\r' {
		i += 1
	}
	if text[i] == 0 || cap < 2 {
		return false
	}
	n := 0
	for text[i] != 0 && text[i] != ' ' && text[i] != '\t' && text[i] != '\n' && text[i] != '\r' {
		if n + 1 >= cap {
			break
		}
		dst[n] = text[i]
		n += 1
		i += 1
	}
	dst[n] = 0
	return n > 0
}

telemetry_skip_dot :: proc(name: [^]u8) -> bool {
	return name[0] == '.' && (name[1] == 0 || (name[1] == '.' && name[2] == 0))
}

@(export)
android_read :: proc(root: cstring, busy: ^f64, names: [^]u8, values: [^]f64, count, overflow: ^c.int) {
	if busy != nil {
		busy^ = -1
	}
	if count != nil {
		count^ = 0
	}
	if overflow != nil {
		overflow^ = 0
	}
	if busy == nil || names == nil || values == nil || count == nil || overflow == nil || root == nil {
		if overflow != nil {
			overflow^ = 1
		}
		return
	}
	path: [4096]u8
	if !telemetry_join(&path[0], len(path), root, "class/kgsl/kgsl-3d0/gpubusy") {
		overflow^ = 1
		return
	}
	file := libc.fopen(cstring(&path[0]), "r")
	if file != nil {
		buf: [256]u8
		n := libc.fread(&buf[0], 1, 255, file)
		libc.fclose(file)
		if n >= 0 && n < 256 {
			buf[n] = 0
			end: [^]u8
			active := libc.strtod(cstring(&buf[0]), &end)
			if cast(uintptr)end != cast(uintptr)&buf[0] && !math.is_nan(active) && !math.is_inf(active) {
				second: [^]u8
				total := libc.strtod(cstring(end), &second)
				if cast(uintptr)second != cast(uintptr)end && !math.is_nan(total) && !math.is_inf(total) && total > 0 && active >= 0 && active <= total {
					busy^ = 100 * active / total
				}
			}
		}
	}
	if busy^ < 0 && telemetry_join(&path[0], len(path), root, "class/devfreq") {
		dir := posix.opendir(cstring(&path[0]))
		if dir != nil {
			for {
				ent := posix.readdir(dir)
				if ent == nil {
					break
				}
				name := ([^]u8)(&ent.d_name[0])
				if telemetry_skip_dot(name) || (!telemetry_has(name, "gpu") && !telemetry_has(name, "mali")) {
					continue
				}
				load: [4096]u8
				if !telemetry_join(&load[0], len(load), cstring(&path[0]), cstring(name)) {
					overflow^ = 1
					break
				}
				leaf: [4096]u8
				if !telemetry_join(&leaf[0], len(leaf), cstring(&load[0]), "load") {
					overflow^ = 1
					break
				}
				value: f64
				if telemetry_number(cstring(&leaf[0]), &value) && value >= 0 && value <= 100 {
					busy^ = value
					break
				}
			}
			posix.closedir(dir)
		}
	}
	if overflow^ != 0 {
		return
	}
	if !telemetry_join(&path[0], len(path), root, "class/thermal") {
		overflow^ = 1
		return
	}
	dir := posix.opendir(cstring(&path[0]))
	if dir == nil {
		return
	}
	for count^ < 8 {
		ent := posix.readdir(dir)
		if ent == nil {
			break
		}
		name := ([^]u8)(&ent.d_name[0])
		if telemetry_skip_dot(name) || !telemetry_starts(name, "thermal_zone") {
			continue
		}
		zone: [4096]u8
		kind_path: [4096]u8
		temp_path: [4096]u8
		if !telemetry_join(&zone[0], len(zone), cstring(&path[0]), cstring(name)) || !telemetry_join(&kind_path[0], len(kind_path), cstring(&zone[0]), "type") || !telemetry_join(&temp_path[0], len(temp_path), cstring(&zone[0]), "temp") {
			overflow^ = 1
			break
		}
		kind_file := libc.fopen(cstring(&kind_path[0]), "r")
		if kind_file == nil {
			continue
		}
		kind_buf: [256]u8
		kind_n := libc.fread(&kind_buf[0], 1, 255, kind_file)
		libc.fclose(kind_file)
		if kind_n < 0 || kind_n >= 256 {
			continue
		}
		kind_buf[kind_n] = 0
		kind: [80]u8
		if !telemetry_token(&kind_buf[0], &kind[0], 80) || (!telemetry_has(&kind[0], "gpu") && !telemetry_has(&kind[0], "cpu") && !telemetry_has(&kind[0], "soc")) {
			continue
		}
		value: f64
		if telemetry_number(cstring(&temp_path[0]), &value) && value >= -40000 && value <= 200000 {
			slot := int(count^) * 80
			telemetry_copy(&names[slot], 80, cstring(&kind[0]))
			values[count^] = value / 1000
			count^ += 1
		}
	}
	posix.closedir(dir)
}
