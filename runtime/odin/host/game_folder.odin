package host

import "core:c"
import "core:c/libc"
import "core:sys/posix"

folder_copy :: proc(dst: [^]u8, cap: int, used: ^int, raw: [^]u8, n: int) -> bool {
	if used^ + n >= cap {
		return false
	}
	for i in 0 ..< n {
		dst[used^ + i] = raw[i]
	}
	used^ += n
	dst[used^] = 0
	return true
}

folder_text :: proc(dst: [^]u8, cap: int, used: ^int, text: string) -> bool {
	raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(text))
	return folder_copy(dst, cap, used, raw, len(text))
}

folder_cstr :: proc(dst: [^]u8, cap: int, used: ^int, text: cstring) -> bool {
	if text == nil {
		return true
	}
	raw := ([^]u8)(cast(uintptr)cast(rawptr)text)
	n := 0
	for raw[n] != 0 {
		n += 1
	}
	return folder_copy(dst, cap, used, raw, n)
}

folder_lower :: proc(ch: u8) -> u8 {
	if ch >= 'A' && ch <= 'Z' {
		return ch + 32
	}
	return ch
}

folder_eq :: proc(name: [^]u8, want: string) -> bool {
	raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(want))
	for i in 0 ..< len(want) {
		if folder_lower(name[i]) != folder_lower(raw[i]) {
			return false
		}
	}
	return name[len(want)] == 0
}

folder_is_dir :: proc(path: cstring) -> bool {
	st: posix.stat_t
	if posix.stat(path, &st) != posix.result.OK {
		return false
	}
	return posix.S_ISDIR(st.st_mode)
}

folder_is_file :: proc(path: cstring) -> bool {
	st: posix.stat_t
	if posix.stat(path, &st) != posix.result.OK {
		return false
	}
	return posix.S_ISREG(st.st_mode)
}

folder_join :: proc(dst: [^]u8, cap: int, base, name: cstring) -> bool {
	n := 0
	if !folder_cstr(dst, cap, &n, base) {
		return false
	}
	if n > 0 && dst[n - 1] != '/' {
		slash := [1]u8{'/'}
		if !folder_copy(dst, cap, &n, &slash[0], 1) {
			return false
		}
	}
	return folder_cstr(dst, cap, &n, name)
}

folder_child :: proc(at: cstring, want: string, out: [^]u8, cap: int) -> bool {
	dir := posix.opendir(at)
	if dir == nil {
		return false
	}
	found := false
	for {
		ent := posix.readdir(dir)
		if ent == nil {
			break
		}
		name := ([^]u8)(&ent.d_name[0])
		if name[0] == '.' && (name[1] == 0 || (name[1] == '.' && name[2] == 0)) {
			continue
		}
		if folder_eq(name, want) {
			found = folder_join(out, cap, at, cstring(name))
			break
		}
	}
	posix.closedir(dir)
	return found
}

folder_resolve :: proc(root: cstring, parts: []string, out: [^]u8, cap: int) -> bool {
	cur: [4096]u8
	next: [4096]u8
	n := 0
	if !folder_cstr(&cur[0], len(cur), &n, root) {
		return false
	}
	for part in parts {
		if !folder_child(cstring(&cur[0]), part, &next[0], len(next)) {
			return false
		}
		n = 0
		if !folder_cstr(&cur[0], len(cur), &n, cstring(&next[0])) {
			return false
		}
	}
	n = 0
	return folder_cstr(out, cap, &n, cstring(&cur[0]))
}

folder_file :: proc(root: cstring, parts: []string) -> bool {
	path: [4096]u8
	if !folder_resolve(root, parts, &path[0], len(path)) {
		return false
	}
	return folder_is_file(cstring(&path[0]))
}

folder_title :: proc(root: cstring, id: [^]u8) -> int {
	meta: [4096]u8
	if !folder_resolve(root, []string{"meta", "meta.xml"}, &meta[0], len(meta)) {
		return 0
	}
	file := libc.fopen(cstring(&meta[0]), "rb")
	if file == nil {
		return 0
	}
	buf: [8192]u8
	n := libc.fread(&buf[0], 1, 8191, file)
	libc.fclose(file)
	if n < 0 || n >= 8191 {
		return -1
	}
	buf[n] = 0
	key := "<title_id"
	key_at := -1
	for i in 0 ..< int(n) {
		ok := true
		for k in 0 ..< len(key) {
			if i + k >= int(n) || folder_lower(buf[i + k]) != u8(key[k]) {
				ok = false
				break
			}
		}
		if ok {
			key_at = i
			break
		}
	}
	if key_at < 0 {
		return 0
	}
	gt := -1
	for i in key_at ..< int(n) {
		if buf[i] == '>' {
			gt = i
			break
		}
	}
	if gt < 0 {
		return 0
	}
	lt := -1
	for i in gt + 1 ..< int(n) {
		if buf[i] == '<' {
			lt = i
			break
		}
	}
	if lt < 0 || lt <= gt + 1 {
		return 0
	}
	count := 0
	for i in gt + 1 ..< lt {
		ch := buf[i]
		hex := (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f') || (ch >= 'A' && ch <= 'F')
		if hex {
			if count >= 16 {
				return 0
			}
			id[count] = folder_lower(ch)
			count += 1
		}
	}
	if count != 16 {
		return 0
	}
	id[16] = 0
	return 1
}

folder_with :: proc(out: [^]u8, cap: int, head: string, path: cstring, fix: string, out_n, overflow: ^c.int) {
	n := 0
	if !folder_text(out, cap, &n, head) || !folder_text(out, cap, &n, "\n\nPath:\n") || !folder_cstr(out, cap, &n, path) || !folder_text(out, cap, &n, "\n\n") || !folder_text(out, cap, &n, fix) {
		overflow^ = 1
		return
	}
	out_n^ = c.int(n)
}

folder_shown :: proc(root: cstring, out: [^]u8, cap: int) -> bool {
	raw := ([^]u8)(cast(uintptr)cast(rawptr)root)
	if root != nil && raw[0] == '/' {
		n := 0
		return folder_cstr(out, cap, &n, root)
	}
	cwd: [4096]u8
	if posix.getcwd(([^]c.char)(&cwd[0]), len(cwd)) == nil {
		return false
	}
	n := 0
	if !folder_cstr(out, cap, &n, cstring(&cwd[0])) {
		return false
	}
	if root == nil || raw[0] == 0 {
		return true
	}
	if n > 0 && out[n - 1] != '/' {
		slash := [1]u8{'/'}
		if !folder_copy(out, cap, &n, &slash[0], 1) {
			return false
		}
	}
	return folder_cstr(out, cap, &n, root)
}

@(export)
game_folder_reason :: proc(root: cstring, out: [^]u8, cap: c.int, out_n, overflow: ^c.int) {
	if out_n != nil {
		out_n^ = 0
	}
	if overflow != nil {
		overflow^ = 0
	}
	if root == nil || out == nil || out_n == nil || overflow == nil || cap < 2 {
		if overflow != nil {
			overflow^ = 1
		}
		return
	}
	fix := "Use the full game with the 1.3.0 update merged into one folder.\nDo not point at an Update / 0005000e\u2026 folder alone.\nRun setup again with both the game and the update."
	missing := "Run setup again and choose your copy of the game."
	if !folder_is_dir(root) {
		shown: [4096]u8
		if !folder_shown(root, &shown[0], len(shown)) {
			overflow^ = 1
			return
		}
		folder_with(out, int(cap), "Game folder not found.", cstring(&shown[0]), missing, out_n, overflow)
		return
	}
	if !folder_file(root, []string{"code", "red-pro2.rpx"}) {
		folder_with(out, int(cap), "Game folder is missing code/red-pro2.rpx.", root, fix, out_n, overflow)
		return
	}
	content: [4096]u8
	if !folder_resolve(root, []string{"content"}, &content[0], len(content)) {
		folder_with(out, int(cap), "Game folder is missing content/.", root, fix, out_n, overflow)
		return
	}
	if !folder_file(root, []string{"meta", "meta.xml"}) {
		folder_with(out, int(cap), "Game folder is missing meta/meta.xml.", root, fix, out_n, overflow)
		return
	}
	id: [17]u8
	title := folder_title(root, &id[0])
	if title < 0 {
		overflow^ = 1
		return
	}
	if title == 1 {
		update := true
		prefix := "0005000e"
		for i in 0 ..< len(prefix) {
			if id[i] != u8(prefix[i]) {
				update = false
			}
		}
		if update {
			head: [160]u8
			n := 0
			if !folder_text(&head[0], len(head), &n, "This folder is only the 1.3.0 update (title ") || !folder_copy(&head[0], len(head), &n, &id[0], 8) || !folder_text(&head[0], len(head), &n, "-") || !folder_copy(&head[0], len(head), &n, &id[8], 8) || !folder_text(&head[0], len(head), &n, "), not the full game.") {
				overflow^ = 1
				return
			}
			folder_with(out, int(cap), string(head[:n]), root, fix, out_n, overflow)
			return
		}
	}
	if !folder_file(root, []string{"content", "Common", "course_res_pack", "1-1.szs"}) {
		folder_with(out, int(cap), "This game folder is incomplete (missing content/Common/course_res_pack/1-1.szs).\nThat usually means only the update was installed.", root, fix, out_n, overflow)
		return
	}
	out[0] = 0
	out_n^ = 0
}
