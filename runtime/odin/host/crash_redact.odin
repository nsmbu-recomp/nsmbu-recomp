package host

import "core:c"

redact_sep :: proc(ch: u8) -> bool {
	return ch == '/' || ch == '\\'
}

redact_lower :: proc(ch: u8) -> u8 {
	if ch >= 'A' && ch <= 'Z' {
		return ch + 32
	}
	return ch
}

redact_prefix_at :: proc(text: [^]u8, at, text_n: int, value: [^]u8, value_n: int, fold, slashes: bool) -> bool {
	if text == nil || value == nil || text_n < value_n {
		return false
	}
	for i in 0 ..< value_n {
		if slashes && redact_sep(text[at + i]) && redact_sep(value[i]) {
			continue
		}
		left := text[at + i]
		right := value[i]
		if fold {
			left = redact_lower(left)
			right = redact_lower(right)
		}
		if left != right {
			return false
		}
	}
	return true
}

redact_home_edge :: proc(ch: u8) -> bool {
	return redact_sep(ch) || ch == ' ' || ch == '\n' || ch == '\r' || ch == '\t' || ch == '"' || ch == '\'' || ch == ')' || ch == ']' || ch == ',' || ch == ';'
}

redact_name_edge :: proc(ch: u8) -> bool {
	return redact_sep(ch) || ch == '\n' || ch == '\r' || ch == '\t' || ch == '"' || ch == '\''
}

redact_put_text :: proc(out: [^]u8, cap: int, used: ^int, text: string) -> bool {
	if used^ + len(text) > cap {
		return false
	}
	raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(text))
	for i in 0 ..< len(text) {
		out[used^] = raw[i]
		used^ += 1
	}
	return true
}

@(export)
crash_redact :: proc(home, user, text: [^]u8, home_n, user_n, text_n: c.int, out: [^]u8, cap: c.int, out_n: ^c.int) {
	if out_n != nil {
		out_n^ = -1
	}
	if out == nil || out_n == nil || cap < 1 {
		return
	}
	hn := int(home_n)
	un := int(user_n)
	tn := int(text_n)
	if hn < 0 || un < 0 || tn < 0 || (tn > 0 && text == nil) {
		return
	}
	limit := int(cap)
	used := 0
	windows := hn >= 3 && home != nil && home[1] == ':' && redact_sep(home[2])
	users := "/Users/"
	homes := "/home/"
	users_raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(users))
	homes_raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(homes))
	i := 0
	for i < tn {
		rest_n := tn - i
		skip := 0
		repl := ""
		if hn > 0 && home != nil && redact_prefix_at(text, i, rest_n, home, hn, windows, windows) {
			if hn == rest_n || redact_home_edge(text[i + hn]) {
				skip = hn
				repl = "~"
			}
		}
		if skip == 0 {
			begin := 0
			if redact_prefix_at(text, i, rest_n, users_raw, len(users), true, false) {
				begin = 7
			} else if redact_prefix_at(text, i, rest_n, homes_raw, len(homes), true, false) {
				begin = 6
			} else if rest_n >= 9 && redact_lower(text[i]) >= 'a' && redact_lower(text[i]) <= 'z' && text[i + 1] == ':' {
				if redact_prefix_at(text, i + 2, rest_n - 2, users_raw, len(users), true, true) {
					begin = 9
				}
			}
			if begin != 0 {
				skip = begin
				for skip < rest_n && !redact_name_edge(text[i + skip]) {
					skip += 1
				}
				repl = "~"
			}
		}
		if skip == 0 && un > 0 && user != nil && redact_prefix_at(text, i, rest_n, user, un, windows, false) {
			skip = un
			repl = "<user>"
		}
		if skip > 0 {
			if !redact_put_text(out, limit, &used, repl) {
				return
			}
			i += skip
		} else {
			if used + 1 > limit {
				return
			}
			out[used] = text[i]
			used += 1
			i += 1
		}
	}
	out_n^ = c.int(used)
}
