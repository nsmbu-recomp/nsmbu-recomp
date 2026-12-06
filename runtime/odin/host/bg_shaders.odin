package host

import "core:c"
import "core:c/libc"

Fact :: struct {
	redrawn: c.bool,
	regular: c.bool,
	read_back: c.bool,
	peeked:   c.bool,
	copied:   c.bool,
}

fact_verdict :: proc(t: Fact) -> c.uint8_t {
	if t.read_back == true || t.peeked == true {
		return 3
	}
	if t.copied == true {
		return 4
	}
	if t.redrawn != true && t.regular != true {
		return 2
	}
	return 0
}

@(export)
bg_classify :: proc(level: c.uint8_t, colors: [^]Fact, color_count: c.int, depth: ^Fact, out: ^c.uint8_t) {
	if out == nil {
		return
	}
	if level != 1 {
		out^ = 1
		return
	}
	if colors != nil {
		for i in 0 ..< int(color_count) {
			v := fact_verdict(colors[i])
			if v != 0 {
				out^ = v
				return
			}
		}
	}
	if depth != nil {
		v := fact_verdict(depth^)
		if v != 0 {
			out^ = v
			return
		}
	}
	out^ = 0
}

@(export)
bg_parse_level :: proc(text: cstring, out: ^c.uint8_t) {
	if out == nil {
		return
	}
	if text != nil {
		bytes := ([^]u8)(cast(uintptr)cast(rawptr)text)
		if bytes[0] == 'f' && bytes[1] == 'a' && bytes[2] == 's' && bytes[3] == 't' && bytes[4] == 0 {
			out^ = 1
			return
		}
	}
	out^ = 0
}

@(export)
bg_verdict_name :: proc(verdict: c.uint8_t, out: ^cstring) {
	if out == nil {
		return
	}
	names := [?]string{
		"left out",
		"option off",
		"new or one-off target",
		"read back",
		"copied",
	}
	if int(verdict) >= len(names) {
		out^ = "?"
		return
	}
	out^ = cast(cstring)raw_data(names[int(verdict)])
}

@(export)
bg_level_name :: proc(level: c.uint8_t, out: ^cstring) {
	if out == nil {
		return
	}
	if level == 1 {
		text := "fast"
		out^ = cast(cstring)raw_data(text)
		return
	}
	text := "off"
	out^ = cast(cstring)raw_data(text)
}

@(export)
bg_level_value :: proc(level: c.uint8_t, out: ^cstring) {
	if out == nil {
		return
	}
	if level == 1 {
		text := "fast"
		out^ = cast(cstring)raw_data(text)
		return
	}
	text := "0"
	out^ = cast(cstring)raw_data(text)
}

@(export)
bg_must_wait :: proc(valid, first_frame: c.bool, last_frame, frame: c.uint64_t, out: ^c.int) {
	if out == nil {
		return
	}
	on := true
	if valid == true {
		if frame == last_frame {
			on = first_frame == true
		} else {
			on = frame < last_frame || frame - last_frame != 1
		}
	}
	out^ = 1 if on else 0
}

@(export)
bg_skipped_frame :: proc(skip_frame, frame: c.uint64_t, out: ^c.int) {
	if out == nil {
		return
	}
	out^ = 1 if skip_frame == frame else 0
}

@(export)
bg_left_out :: proc(present: c.bool, left, frame: c.uint64_t, out: ^c.int) {
	if out == nil {
		return
	}
	out^ = 1 if present == true && left == frame else 0
}

facts_within :: proc(at, frame, window: c.uint64_t) -> bool {
	never := c.uint64_t(0xFFFFFFFFFFFFFFFF)
	return at != never && at <= frame && frame - at <= window
}

@(export)
bg_facts :: proc(present, valid, first: c.bool, last: c.uint64_t, regular: c.bool, read_back, peeked, copied, copy_run, frame: c.uint64_t, out: ^Fact) {
	if out == nil {
		return
	}
	out^ = {}
	if present != true {
		return
	}
	wait: c.int
	bg_must_wait(valid, first, last, frame, &wait)
	out.redrawn = wait == 0
	out.read_back = facts_within(read_back, frame, 120)
	out.peeked = facts_within(peeked, frame, 120)
	out.regular = regular == true
	never := c.uint64_t(0xFFFFFFFFFFFFFFFF)
	every := facts_within(copied, frame, 1) && copy_run != never && copy_run < copied
	out.copied = facts_within(copied, frame, 120) && !every
}

report_add :: proc(out: [^]u8, cap, at: int, text: cstring) -> int {
	if out == nil || text == nil || at < 0 {
		return -1
	}
	pos := at
	bytes := ([^]u8)(cast(uintptr)cast(rawptr)text)
	i := 0
	for {
		b := bytes[i]
		if b == 0 {
			if pos >= cap {
				return -1
			}
			out[pos] = 0
			return pos
		}
		if pos+1 >= cap {
			return -1
		}
		out[pos] = b
		pos += 1
		i += 1
	}
}

@(export)
bg_enabled :: proc(level: c.uint8_t, out: ^c.int) {
	if out == nil {
		return
	}
	out^ = 1 if level != 0 else 0
}

@(export)
bg_wait_budget :: proc(text: cstring, out: ^f64) {
	if out == nil {
		return
	}
	v := 4.0
	if text != nil {
		bytes := ([^]u8)(cast(uintptr)cast(rawptr)text)
		if bytes[0] != 0 {
			v = f64(libc.atof(text))
		}
	}
	if v < 0 {
		v = 0
	}
	if v > 1000 {
		v = 1000
	}
	out^ = v
}

@(export)
bg_budget_left :: proc(spent, budget: c.uint64_t, out: ^c.uint64_t) {
	if out == nil {
		return
	}
	if spent >= budget {
		out^ = 0
		return
	}
	out^ = budget - spent
}

@(export)
bg_report_line :: proc(level_name, source: cstring, skipped, skip_frames, budget_waits, budget_wait_ns, budget_ran_out, peeks, copies: c.uint64_t, exact: [^]c.uint64_t, exact_n: c.int, out: [^]u8, cap: c.int, out_n: ^c.int) {
	if out_n == nil {
		return
	}
	out_n^ = -1
	if out == nil || cap < 2 || level_name == nil || source == nil || exact == nil {
		return
	}
	prefix: [512]u8
	ms := f64(budget_wait_ns) / 1e6
	wrote := libc.snprintf(&prefix[0], 512,
		"Shader compile: %s (%s). Draws left out while compiling: %llu in %llu frames; budget waits %llu (%.0f ms, %llu ran out); depth peeks kept: %llu; copies after a left-out draw: %llu. Exact waits:",
		level_name, source, c.ulonglong(skipped), c.ulonglong(skip_frames), c.ulonglong(budget_waits), ms,
		c.ulonglong(budget_ran_out), c.ulonglong(peeks), c.ulonglong(copies))
	used := wrote
	if wrote <= 0 || wrote >= 512 {
		used = 0
		for used < 511 && prefix[used] != 0 {
			used += 1
		}
	}
	pos := 0
	for i in 0 ..< used {
		if pos+1 >= int(cap) {
			return
		}
		out[pos] = prefix[i]
		pos += 1
	}
	any := false
	for v in 1 ..< int(exact_n) {
		if exact[v] == 0 {
			continue
		}
		gap := ", " if any else " "
		pos = report_add(out, int(cap), pos, cstring(raw_data(gap)))
		if pos < 0 {
			return
		}
		name: cstring
		bg_verdict_name(c.uint8_t(v), &name)
		pos = report_add(out, int(cap), pos, name)
		if pos < 0 {
			return
		}
		pos = report_add(out, int(cap), pos, " ")
		if pos < 0 {
			return
		}
		num: [32]u8
		libc.snprintf(&num[0], 32, "%llu", c.ulonglong(exact[v]))
		pos = report_add(out, int(cap), pos, cstring(&num[0]))
		if pos < 0 {
			return
		}
		any = true
	}
	if !any {
		pos = report_add(out, int(cap), pos, " none")
		if pos < 0 {
			return
		}
	}
	pos = report_add(out, int(cap), pos, "\n")
	if pos < 0 {
		return
	}
	out_n^ = c.int(pos)
}
