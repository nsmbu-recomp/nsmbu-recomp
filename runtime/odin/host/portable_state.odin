package host

import "base:runtime"
import "core:c"
import "core:c/libc"
import "core:strings"

@(private = "file")
crc32_table: [256]u32

@(private = "file")
crc32_table_ready: bool

crc32_init_table :: proc() {
	if crc32_table_ready {
		return
	}
	for i in 0 ..< 256 {
		c: u32 = u32(i)
		for _ in 0 ..< 8 {
			if c & 1 != 0 {
				c = 0xEDB88320 ~ (c >> 1)
			} else {
				c >>= 1
			}
		}
		crc32_table[i] = c
	}
	crc32_table_ready = true
}

@(export)
pstate_crc32 :: proc(data: [^]u8, n: c.size_t, crc: u32) -> u32 {
	if data == nil || n == 0 {
		return crc
	}
	crc32_init_table()
	c := ~crc
	for i in 0 ..< n {
		c = crc32_table[(c ~ u32(data[i])) & 0xFF] ~ (c >> 8)
	}
	return ~c
}

@(export)
pstate_seal_savedata :: proc(block: [^]u8, n: c.size_t) {
	if block == nil || n != 0xA94 {
		return
	}
	sum: u32 = 0
	complement: u32 = 0
	for i in 0 ..< 0xA8C {
		b := u32(block[i])
		sum += b
		complement += ~b
	}
	block[0xA8C] = u8(sum >> 24)
	block[0xA8D] = u8(sum >> 16)
	block[0xA8E] = u8(sum >> 8)
	block[0xA8F] = u8(sum)
	block[0xA90] = u8(complement >> 24)
	block[0xA91] = u8(complement >> 16)
	block[0xA92] = u8(complement >> 8)
	block[0xA93] = u8(complement)
}

@(export)
pstate_savedata_ok :: proc(block: [^]u8, n: c.size_t, out: ^c.int) {
	if out == nil {
		return
	}
	out^ = 0
	if block == nil || n != 0xA94 {
		return
	}
	sum: u32 = 0
	complement: u32 = 0
	for i in 0 ..< 0xA8C {
		b := u32(block[i])
		sum += b
		complement += ~b
	}
	got_sum := u32(block[0xA8C]) << 24 | u32(block[0xA8D]) << 16 | u32(block[0xA8E]) << 8 | u32(block[0xA8F])
	got_complement := u32(block[0xA90]) << 24 | u32(block[0xA91]) << 16 | u32(block[0xA92]) << 8 | u32(block[0xA93])
	match := got_sum == sum && got_complement == complement
	out^ = 1 if match else 0
}

unhex_nib :: proc(c: u8) -> int {
	if c >= '0' && c <= '9' {
		return int(c - '0')
	}
	if c >= 'a' && c <= 'f' {
		return int(c - 'a' + 10)
	}
	if c >= 'A' && c <= 'F' {
		return int(c - 'A' + 10)
	}
	return -1
}

@(export)
pstate_unhex :: proc(text: [^]u8, n: c.int, out: [^]u8, out_cap: c.int, out_n, mode, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if mode != nil {
		mode^ = 1
	}
	if out_n != nil {
		out_n^ = 0
	}
	if fail == nil || mode == nil || out_n == nil || n < 0 || out_cap < 0 || (n > 0 && text == nil) {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	if int(n) > 262144 || int(n) / 2 > int(out_cap) {
		fail^ = 1
		return
	}
	if int(n) % 2 != 0 {
		mode^ = 1
		return
	}
	bytes := int(n) / 2
	for i in 0 ..< bytes {
		out[i] = 0
	}
	for i in 0 ..< bytes {
		a := unhex_nib(text[2 * i])
		b := unhex_nib(text[2 * i + 1])
		if a < 0 || b < 0 {
			out_n^ = c.int(bytes)
			mode^ = 2
			return
		}
		out[i] = u8(a << 4 | b)
	}
	out_n^ = c.int(bytes)
	mode^ = 0
}

parse_space :: proc(c: u8) -> bool {
	return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' || c == '\r'
}

@(export)
pstate_parse_floats :: proc(text: [^]u8, n: c.int, count: c.int, out: [^]f32, ok, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if ok != nil {
		ok^ = 0
	}
	if fail == nil || ok == nil || n < 0 || count < 0 || count > 8 || int(n) > 4096 || (count > 0 && out == nil) || (n > 0 && text == nil) {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	at := 0
	for i in 0 ..< int(count) {
		end: [^]u8
		start := cast(cstring)cast(rawptr)(uintptr(text) + uintptr(at))
		v := libc.strtof(start, &end)
		next := int(uintptr(cast(rawptr)end) - uintptr(text))
		if next == at {
			return
		}
		out[i] = f32(v)
		at = next
	}
	for at < int(n) {
		if !parse_space(text[at]) {
			return
		}
		at += 1
	}
	ok^ = 1
}

@(export)
pstate_parse_int :: proc(text: [^]u8, n: c.int, out: ^c.longlong, ok, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if ok != nil {
		ok^ = 0
	}
	if fail == nil || ok == nil || out == nil || n < 0 || int(n) > 4096 || (n > 0 && text == nil) {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	end: [^]u8
	libc.errno()^ = 0
	v := libc.strtoll(cast(cstring)text, &end, 10)
	if libc.errno()^ == libc.ERANGE {
		return
	}
	next := int(uintptr(cast(rawptr)end) - uintptr(text))
	if next == 0 {
		return
	}
	for next < int(n) {
		if !parse_space(text[next]) {
			return
		}
		next += 1
	}
	out^ = v
	ok^ = 1
}

@(export)
pstate_hex :: proc(data: [^]u8, n: c.int, out: [^]u8, out_cap: c.int, out_n, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if out_n != nil {
		out_n^ = 0
	}
	if fail == nil || out_n == nil || out == nil || n < 0 || int(n) > 131072 || int(out_cap) < int(n) * 2 || (n > 0 && data == nil) {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	digits := "0123456789abcdef"
	raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(digits))
	for i in 0 ..< int(n) {
		b := data[i]
		out[2 * i] = raw[int(b >> 4)]
		out[2 * i + 1] = raw[int(b & 15)]
	}
	out_n^ = n * 2
}

@(export)
pstate_clean :: proc(text: [^]u8, n: c.int, out: [^]u8, out_cap: c.int, out_n, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if out_n != nil {
		out_n^ = 0
	}
	if fail == nil || out_n == nil || out == nil || n < 0 || int(n) > 4096 || int(out_cap) < 128 || (n > 0 && text == nil) {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	count := 0
	for i in 0 ..< int(n) {
		c := text[i]
		if c >= 0x20 && c != 0x7F && count < 128 {
			out[count] = c
			count += 1
		}
	}
	out_n^ = c.int(count)
}

@(export)
pstate_fnum :: proc(value: f32, out: [^]u8, out_cap: c.int, out_n, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if out_n != nil {
		out_n^ = 0
	}
	if fail == nil || out_n == nil || out == nil || out_cap < 64 {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	wrote := libc.snprintf(out, uint(out_cap), "%.9g", c.double(value))
	if wrote < 0 || int(wrote) >= int(out_cap) {
		fail^ = 1
		return
	}
	out_n^ = c.int(wrote)
}

pstate_put_bytes :: proc(out: [^]u8, cap: int, at: ^int, src: [^]u8, n: int) -> bool {
	if n == 0 {
		return true
	}
	if src == nil || n < 0 || at^ + n > cap {
		return false
	}
	for i in 0 ..< n {
		out[at^ + i] = src[i]
	}
	at^ += n
	return true
}

pstate_put_text :: proc(out: [^]u8, cap: int, at: ^int, text: string) -> bool {
	if len(text) == 0 {
		return true
	}
	raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(text))
	return pstate_put_bytes(out, cap, at, raw, len(text))
}

pstate_text_eq :: proc(text: [^]u8, n: int, want: string) -> bool {
	if n != len(want) {
		return false
	}
	if n == 0 {
		return true
	}
	if text == nil {
		return false
	}
	raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(want))
	for i in 0 ..< n {
		if text[i] != raw[i] {
			return false
		}
	}
	return true
}

pstate_put_clean :: proc(out: [^]u8, cap: int, at: ^int, text: [^]u8, n: c.int) -> bool {
	buf: [128]u8
	got, bad: c.int
	pstate_clean(text, n, &buf[0], 128, &got, &bad)
	if bad != 0 || got < 0 {
		return false
	}
	return pstate_put_bytes(out, cap, at, &buf[0], int(got))
}

pstate_put_fnum :: proc(out: [^]u8, cap: int, at: ^int, value: f32) -> bool {
	buf: [64]u8
	got, bad: c.int
	pstate_fnum(value, &buf[0], 64, &got, &bad)
	if bad != 0 || got < 0 {
		return false
	}
	return pstate_put_bytes(out, cap, at, &buf[0], int(got))
}

pstate_put_hex :: proc(out: [^]u8, cap: int, at: ^int, data: [^]u8, n: c.int) -> bool {
	remain := cap - at^
	if remain < 0 {
		return false
	}
	got, bad: c.int
	dest := cast([^]u8)cast(rawptr)(uintptr(out) + uintptr(at^))
	pstate_hex(data, n, dest, c.int(remain), &got, &bad)
	if bad != 0 || got < 0 {
		return false
	}
	at^ += int(got)
	return true
}

pstate_put_i32 :: proc(out: [^]u8, cap: int, at: ^int, value: c.int) -> bool {
	buf: [32]u8
	wrote := libc.snprintf(&buf[0], 32, "%d", value)
	if wrote < 0 || int(wrote) >= 32 {
		return false
	}
	return pstate_put_bytes(out, cap, at, &buf[0], int(wrote))
}

pstate_put_u32 :: proc(out: [^]u8, cap: int, at: ^int, value: c.uint) -> bool {
	buf: [32]u8
	wrote := libc.snprintf(&buf[0], 32, "%u", value)
	if wrote < 0 || int(wrote) >= 32 {
		return false
	}
	return pstate_put_bytes(out, cap, at, &buf[0], int(wrote))
}

@(export)
pstate_write :: proc(
	format: c.int, title_version: c.uint,
	title_id: [^]u8, title_id_n: c.int,
	game_hash: [^]u8, game_hash_n: c.int,
	runtime_text: [^]u8, runtime_n: c.int,
	created: [^]u8, created_n: c.int,
	player_name: [^]u8, player_name_n: c.int,
	place: [^]u8, place_n: c.int,
	stage: [^]u8, stage_n: c.int,
	controller, file_slot, world, course, section, node: c.int,
	start_point, start_room, layer, room, angle_y, player_proc: c.int,
	on_ship, has_ship, ship_angle_y, date: c.int,
	pos0, pos1, pos2, ship0, ship1, ship2, time_of_day: f32,
	savedata: [^]u8, savedata_n: c.int,
	hd_player: [^]u8, hd_player_n: c.int,
	hd_status: [^]u8, hd_status_n: c.int,
	hd_event: [^]u8, hd_event_n: c.int,
	hd_map: [^]u8, hd_map_n: c.int,
	out: [^]u8, out_cap: c.int, why: [^]u8, why_cap: c.int,
	out_n, ok, fail: ^c.int,
) {
	if fail != nil {
		fail^ = 0
	}
	if ok != nil {
		ok^ = 0
	}
	if out_n != nil {
		out_n^ = 0
	}
	if fail == nil || ok == nil || out_n == nil || out == nil || why == nil || out_cap < 64 || why_cap < 64 {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	why[0] = 0
	course_place := pstate_text_eq(place, int(place_n), "course")
	map_place := pstate_text_eq(place, int(place_n), "map")
	nsmbu := course_place || map_place
	if int(place_n) > 0 && !nsmbu {
		libc.snprintf(why, uint(why_cap), "invalid place")
		return
	}
	if controller < 0 || controller > 3 {
		libc.snprintf(why, uint(why_cap), "invalid controller")
		return
	}
	if nsmbu {
		if int(savedata_n) != 0xB134 {
			libc.snprintf(why, uint(why_cap), "field savedata has %d bytes, expected %d", savedata_n, c.int(0xB134))
			return
		}
		if world < 0 || world > 8 || course < -1 || course > 255 {
			libc.snprintf(why, uint(why_cap), "invalid course")
			return
		}
		if map_place && (section < 0 || section > 1 || node < 0 || node > 255) {
			libc.snprintf(why, uint(why_cap), "invalid map")
			return
		}
		if file_slot < 0 || file_slot > 2 {
			libc.snprintf(why, uint(why_cap), "invalid file_slot")
			return
		}
	} else if int(savedata_n) != 0xA94 || int(hd_player_n) != 16 || int(hd_status_n) != 4 || int(hd_event_n) != 20 || int(hd_map_n) != 220 {
		key := "savedata"
		got := int(savedata_n)
		want := 0xA94
		if int(savedata_n) == 0xA94 && int(hd_player_n) != 16 {
			key = "hd_player"
			got = int(hd_player_n)
			want = 16
		} else if int(savedata_n) == 0xA94 && int(hd_player_n) == 16 && int(hd_status_n) != 4 {
			key = "hd_status"
			got = int(hd_status_n)
			want = 4
		} else if int(savedata_n) == 0xA94 && int(hd_player_n) == 16 && int(hd_status_n) == 4 && int(hd_event_n) != 20 {
			key = "hd_event"
			got = int(hd_event_n)
			want = 20
		} else if int(savedata_n) == 0xA94 && int(hd_player_n) == 16 && int(hd_status_n) == 4 && int(hd_event_n) == 20 {
			key = "hd_map"
			got = int(hd_map_n)
			want = 220
		}
		libc.snprintf(why, uint(why_cap), "field %s has %d bytes, expected %d", cast(cstring)cast(rawptr)raw_data(key), c.int(got), c.int(want))
		return
	}
	at := 0
	cap := int(out_cap) - 1
	built := pstate_put_text(out, cap, &at, "# NSMBU portable save state: the save file and the place (no game code).\n")
	built = built && pstate_put_text(out, cap, &at, "# Attach it to a bug report together with your save file (rp_personal_savedata.dat). Load: copy it\n")
	built = built && pstate_put_text(out, cap, &at, "# into the states folder as slotN.nsstate and load slot N, or start with NSMBU_PORTABLE_LOAD=<this file>.\n")
	built = built && pstate_put_text(out, cap, &at, "format = ") && pstate_put_i32(out, cap, &at, format) && pstate_put_text(out, cap, &at, "\n")
	built = built && pstate_put_text(out, cap, &at, "title_id = ") && pstate_put_clean(out, cap, &at, title_id, title_id_n) && pstate_put_text(out, cap, &at, "\n")
	built = built && pstate_put_text(out, cap, &at, "title_version = ") && pstate_put_u32(out, cap, &at, title_version) && pstate_put_text(out, cap, &at, "\n")
	built = built && pstate_put_text(out, cap, &at, "game_hash = ") && pstate_put_clean(out, cap, &at, game_hash, game_hash_n) && pstate_put_text(out, cap, &at, "\n")
	built = built && pstate_put_text(out, cap, &at, "runtime = ") && pstate_put_clean(out, cap, &at, runtime_text, runtime_n) && pstate_put_text(out, cap, &at, "\n")
	built = built && pstate_put_text(out, cap, &at, "created = ") && pstate_put_clean(out, cap, &at, created, created_n) && pstate_put_text(out, cap, &at, "\n")
	if controller != 0 {
		built = built && pstate_put_text(out, cap, &at, "controller = ") && pstate_put_i32(out, cap, &at, controller) && pstate_put_text(out, cap, &at, "\n")
	}
	built = built && pstate_put_text(out, cap, &at, "file_slot = ") && pstate_put_i32(out, cap, &at, file_slot) && pstate_put_text(out, cap, &at, "\n")
	built = built && pstate_put_text(out, cap, &at, "player_name = ") && pstate_put_clean(out, cap, &at, player_name, player_name_n) && pstate_put_text(out, cap, &at, "\n")
	if nsmbu {
		built = built && pstate_put_text(out, cap, &at, "place = ") && pstate_put_bytes(out, cap, &at, place, int(place_n)) && pstate_put_text(out, cap, &at, "\n")
		built = built && pstate_put_text(out, cap, &at, "stage = ") && pstate_put_clean(out, cap, &at, stage, stage_n) && pstate_put_text(out, cap, &at, "\n")
		built = built && pstate_put_text(out, cap, &at, "world = ") && pstate_put_i32(out, cap, &at, world) && pstate_put_text(out, cap, &at, "\n")
		built = built && pstate_put_text(out, cap, &at, "course = ") && pstate_put_i32(out, cap, &at, course) && pstate_put_text(out, cap, &at, "\n")
		if course_place {
			built = built && pstate_put_text(out, cap, &at, "player_pos = ")
			built = built && pstate_put_fnum(out, cap, &at, pos0) && pstate_put_text(out, cap, &at, " ")
			built = built && pstate_put_fnum(out, cap, &at, pos1) && pstate_put_text(out, cap, &at, " ")
			built = built && pstate_put_fnum(out, cap, &at, pos2) && pstate_put_text(out, cap, &at, "\n")
		}
		if map_place {
			built = built && pstate_put_text(out, cap, &at, "section = ") && pstate_put_i32(out, cap, &at, section) && pstate_put_text(out, cap, &at, "\n")
			built = built && pstate_put_text(out, cap, &at, "node = ") && pstate_put_i32(out, cap, &at, node) && pstate_put_text(out, cap, &at, "\n")
		}
		built = built && pstate_put_text(out, cap, &at, "savedata = ") && pstate_put_hex(out, cap, &at, savedata, savedata_n) && pstate_put_text(out, cap, &at, "\n")
	} else {
		built = built && pstate_put_text(out, cap, &at, "stage = ") && pstate_put_clean(out, cap, &at, stage, stage_n) && pstate_put_text(out, cap, &at, "\n")
		built = built && pstate_put_text(out, cap, &at, "start_point = ") && pstate_put_i32(out, cap, &at, start_point) && pstate_put_text(out, cap, &at, "\n")
		built = built && pstate_put_text(out, cap, &at, "start_room = ") && pstate_put_i32(out, cap, &at, start_room) && pstate_put_text(out, cap, &at, "\n")
		built = built && pstate_put_text(out, cap, &at, "layer = ") && pstate_put_i32(out, cap, &at, layer) && pstate_put_text(out, cap, &at, "\n")
		built = built && pstate_put_text(out, cap, &at, "room = ") && pstate_put_i32(out, cap, &at, room) && pstate_put_text(out, cap, &at, "\n")
		built = built && pstate_put_text(out, cap, &at, "player_pos = ")
		built = built && pstate_put_fnum(out, cap, &at, pos0) && pstate_put_text(out, cap, &at, " ")
		built = built && pstate_put_fnum(out, cap, &at, pos1) && pstate_put_text(out, cap, &at, " ")
		built = built && pstate_put_fnum(out, cap, &at, pos2) && pstate_put_text(out, cap, &at, "\n")
		built = built && pstate_put_text(out, cap, &at, "player_angle_y = ") && pstate_put_i32(out, cap, &at, angle_y) && pstate_put_text(out, cap, &at, "\n")
		built = built && pstate_put_text(out, cap, &at, "player_proc = ") && pstate_put_i32(out, cap, &at, player_proc) && pstate_put_text(out, cap, &at, "\n")
		built = built && pstate_put_text(out, cap, &at, "on_ship = ") && pstate_put_text(out, cap, &at, "1" if on_ship != 0 else "0") && pstate_put_text(out, cap, &at, "\n")
		built = built && pstate_put_text(out, cap, &at, "has_ship = ") && pstate_put_text(out, cap, &at, "1" if has_ship != 0 else "0") && pstate_put_text(out, cap, &at, "\n")
		built = built && pstate_put_text(out, cap, &at, "ship_pos = ")
		built = built && pstate_put_fnum(out, cap, &at, ship0) && pstate_put_text(out, cap, &at, " ")
		built = built && pstate_put_fnum(out, cap, &at, ship1) && pstate_put_text(out, cap, &at, " ")
		built = built && pstate_put_fnum(out, cap, &at, ship2) && pstate_put_text(out, cap, &at, "\n")
		built = built && pstate_put_text(out, cap, &at, "ship_angle_y = ") && pstate_put_i32(out, cap, &at, ship_angle_y) && pstate_put_text(out, cap, &at, "\n")
		built = built && pstate_put_text(out, cap, &at, "time_of_day = ") && pstate_put_fnum(out, cap, &at, time_of_day) && pstate_put_text(out, cap, &at, "\n")
		built = built && pstate_put_text(out, cap, &at, "date = ") && pstate_put_i32(out, cap, &at, date) && pstate_put_text(out, cap, &at, "\n")
		built = built && pstate_put_text(out, cap, &at, "savedata = ") && pstate_put_hex(out, cap, &at, savedata, savedata_n) && pstate_put_text(out, cap, &at, "\n")
		built = built && pstate_put_text(out, cap, &at, "hd_player = ") && pstate_put_hex(out, cap, &at, hd_player, hd_player_n) && pstate_put_text(out, cap, &at, "\n")
		built = built && pstate_put_text(out, cap, &at, "hd_status = ") && pstate_put_hex(out, cap, &at, hd_status, hd_status_n) && pstate_put_text(out, cap, &at, "\n")
		built = built && pstate_put_text(out, cap, &at, "hd_event = ") && pstate_put_hex(out, cap, &at, hd_event, hd_event_n) && pstate_put_text(out, cap, &at, "\n")
		built = built && pstate_put_text(out, cap, &at, "hd_map = ") && pstate_put_hex(out, cap, &at, hd_map, hd_map_n) && pstate_put_text(out, cap, &at, "\n")
	}
	if !built {
		fail^ = 1
		return
	}
	ck: [32]u8
	sum := pstate_crc32(out, c.size_t(at), 0)
	wrote := libc.snprintf(&ck[0], 32, "crc32:%08X", c.uint(sum))
	if wrote < 0 || int(wrote) >= 32 {
		fail^ = 1
		return
	}
	built = pstate_put_text(out, cap, &at, "checksum = ") && pstate_put_bytes(out, cap, &at, &ck[0], int(wrote)) && pstate_put_text(out, cap, &at, "\n")
	if !built || at >= int(out_cap) {
		fail^ = 1
		return
	}
	out[at] = 0
	blob_why: [256]u8
	checked := pstate_blob_check(cast(cstring)cast(rawptr)out, &blob_why[0], 256)
	if checked == false {
		libc.snprintf(why, uint(why_cap), "refused to write: %s", cast(cstring)cast(rawptr)&blob_why[0])
		return
	}
	out_n^ = c.int(at)
	ok^ = 1
}

line_put :: proc(dst: [^]u8, cap: int, text: string) -> bool {
	if dst == nil || len(text) + 1 > cap {
		return false
	}
	raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(text))
	for i in 0 ..< len(text) {
		dst[i] = raw[i]
	}
	dst[len(text)] = 0
	return true
}

line_trim :: proc(text: [^]u8, lo, hi: int) -> (int, int) {
	a := lo
	b := hi
	for a < b {
		c := text[a]
		if c != ' ' && c != '\t' && c != '\r' {
			break
		}
		a += 1
	}
	for b > a {
		c := text[b - 1]
		if c != ' ' && c != '\t' && c != '\r' {
			break
		}
		b -= 1
	}
	return a, b
}

line_store :: proc(blob: [^]u8, at: ^int, cap: int, text: [^]u8, lo, hi: int) -> bool {
	n := hi - lo
	if n < 0 || at^ > cap - 4 - n {
		return false
	}
	blob[at^] = u8(n)
	blob[at^ + 1] = u8(n >> 8)
	blob[at^ + 2] = u8(n >> 16)
	blob[at^ + 3] = u8(n >> 24)
	at^ += 4
	for i in 0 ..< n {
		blob[at^ + i] = text[lo + i]
	}
	at^ += n
	return true
}

@(export)
pstate_lines :: proc(text: [^]u8, n: c.int, body_n: ^c.int, why: [^]u8, why_cap: c.int, ck: [^]u8, ck_cap: c.int, pair_n: ^c.int, blob: [^]u8, blob_cap: c.int, ok, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if ok != nil {
		ok^ = 0
	}
	if body_n != nil {
		body_n^ = 0
	}
	if pair_n != nil {
		pair_n^ = 0
	}
	if fail == nil || ok == nil || body_n == nil || pair_n == nil || why == nil || ck == nil || why_cap < 64 || ck_cap < 2 || n < 0 || (n > 0 && text == nil) || (blob_cap > 0 && blob == nil) {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	if n > 128 * 1024 {
		if !line_put(why, int(why_cap), "file is larger than 128 KB") {
			fail^ = 1
		}
		return
	}
	at := 0
	pairs := 0
	used := 0
	for at < int(n) {
		end := at
		for end < int(n) && text[end] != '\n' {
			end += 1
		}
		start := at
		next := end + 1
		if end - at > 128 * 1024 {
			pair_n^ = c.int(pairs)
			if !line_put(why, int(why_cap), "line too long") {
				fail^ = 1
			}
			return
		}
		lo, hi := line_trim(text, at, end)
		at = next
		if lo == hi || text[lo] == '#' {
			continue
		}
		eq := lo
		for eq < hi && text[eq] != '=' {
			eq += 1
		}
		if eq == hi {
			pair_n^ = c.int(pairs)
			if !line_put(why, int(why_cap), "not a portable save state (line without '=')") {
				fail^ = 1
			}
			return
		}
		k0, k1 := line_trim(text, lo, eq)
		v0, v1 := line_trim(text, eq + 1, hi)
		key_is_checksum := k1 - k0 == 8
		if key_is_checksum {
			mark := "checksum"
			raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(mark))
			for i in 0 ..< 8 {
				if text[k0 + i] != raw[i] {
					key_is_checksum = false
				}
			}
		}
		if key_is_checksum {
			if v1 - v0 + 1 > int(ck_cap) {
				fail^ = 1
				return
			}
			for i in 0 ..< v1 - v0 {
				ck[i] = text[v0 + i]
			}
			ck[v1 - v0] = 0
			body_n^ = c.int(start)
			pair_n^ = c.int(pairs)
			rest := at
			if rest > int(n) {
				rest = int(n)
			}
			r0, r1 := line_trim(text, rest, int(n))
			if r0 != r1 {
				if !line_put(why, int(why_cap), "data after the checksum") {
					fail^ = 1
				}
				return
			}
			ok^ = 1
			if !line_put(why, int(why_cap), "") {
				fail^ = 1
			}
			return
		}
		if pairs >= 256 || !line_store(blob, &used, int(blob_cap), text, k0, k1) || !line_store(blob, &used, int(blob_cap), text, v0, v1) {
			fail^ = 1
			return
		}
		pairs += 1
	}
	pair_n^ = c.int(pairs)
	if !line_put(why, int(why_cap), "no checksum (file is truncated?)") {
		fail^ = 1
	}
}

@(private = "file")
nsmbu_seal_crc :: proc(block: [^]u8, offset: int, payload: int) {
	crc := pstate_crc32(block[offset:], c.size_t(payload), 0)
	at := offset + payload
	block[at + 0] = u8(crc >> 24)
	block[at + 1] = u8(crc >> 16)
	block[at + 2] = u8(crc >> 8)
	block[at + 3] = u8(crc)
}

@(export)
pstate_seal_nsmbu_savedata :: proc(block: [^]u8, n: c.size_t) {
	if block == nil || n != 0xB134 {
		return
	}
	nsmbu_seal_crc(block, 0, 0xC)
	for i in 0 ..< 6 {
		nsmbu_seal_crc(block, 0x10 + i * 0x204, 0x200)
	}
	for i in 0 ..< 6 {
		nsmbu_seal_crc(block, 0xC28 + i * 0x204, 0x200)
	}
	nsmbu_seal_crc(block, 0x1840, 0x3608)
	nsmbu_seal_crc(block, 0x4E4C, 0xA4)
	nsmbu_seal_crc(block, 0x4EF4, 0x5F34)
	nsmbu_seal_crc(block, 0xAE2C, 0x90)
	nsmbu_seal_crc(block, 0xAEC0, 0x270)
}

@(private = "file")
nsmbu_block_crc_ok :: proc(data: [^]u8, offset: int, payload: int) -> bool {
	at := offset + payload
	stored :=
		u32(data[at]) << 24 |
		u32(data[at + 1]) << 16 |
		u32(data[at + 2]) << 8 |
		u32(data[at + 3])
	return stored == pstate_crc32(data[offset:], c.size_t(payload), 0)
}

@(export)
pstate_nsmbu_savedata_ok :: proc(data: [^]u8, n: c.size_t) -> c.bool {
	if data == nil || n != 0xB134 {
		return false
	}
	if data[0] != 'R' || data[1] != 'P' || data[2] != 'S' || data[3] != 'D' {
		return false
	}
	if data[4] != 1 || data[5] != 0 {
		return false
	}
	if !nsmbu_block_crc_ok(data, 0, 0xC) {
		return false
	}
	for i in 0 ..< 6 {
		if !nsmbu_block_crc_ok(data, 0x10 + i * 0x204, 0x200) {
			return false
		}
		if !nsmbu_block_crc_ok(data, 0xC28 + i * 0x204, 0x200) {
			return false
		}
	}
	if !nsmbu_block_crc_ok(data, 0x1840, 0x3608) {
		return false
	}
	if !nsmbu_block_crc_ok(data, 0x4E4C, 0xA4) {
		return false
	}
	if !nsmbu_block_crc_ok(data, 0x4EF4, 0x5F34) {
		return false
	}
	if !nsmbu_block_crc_ok(data, 0xAE2C, 0x90) {
		return false
	}
	if !nsmbu_block_crc_ok(data, 0xAEC0, 0x270) {
		return false
	}
	return true
}

@(private = "file")
PSTATE_MAX_TEXT :: 128

@(private = "file")
Pstate_KV :: struct {
	key:   string,
	value: string,
}

@(private = "file")
pstate_trim :: proc(s: string) -> string {
	start := 0
	for start < len(s) && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r') {
		start += 1
	}
	end := len(s)
	for end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r') {
		end -= 1
	}
	return s[start:end]
}

@(private = "file")
pstate_why_write :: proc(why: [^]u8, why_cap: c.size_t, msg: string) {
	if why == nil || why_cap == 0 {
		return
	}
	n := min(len(msg), int(why_cap) - 1)
	if n > 0 {
		copy(why[:n], msg[:n])
	}
	why[n] = 0
}

@(private = "file")
pstate_why_clear :: proc(why: [^]u8, why_cap: c.size_t) {
	if why != nil && why_cap > 0 {
		why[0] = 0
	}
}

@(private = "file")
pstate_blob_field_size :: proc(key: string) -> (size: int, ok: bool) {
	switch key {
	case "hd_player":
		return 16, true
	case "hd_status":
		return 4, true
	case "hd_event":
		return 20, true
	case "hd_map":
		return 220, true
	case "savedata":
		return 0, true
	}
	return 0, false
}

@(private = "file")
pstate_is_text_key :: proc(key: string) -> bool {
	switch key {
	case "format", "title_id", "title_version", "game_hash", "runtime", "created",
	     "file_slot", "player_name", "place", "world", "course", "section", "node",
	     "stage", "start_point", "start_room", "layer", "room", "player_pos",
	     "player_angle_y", "player_proc", "on_ship", "has_ship", "ship_pos",
	     "ship_angle_y", "time_of_day", "date", "controller":
		return true
	}
	return false
}

@(private = "file")
pstate_lines_of :: proc(
	text: string,
	kv: ^[dynamic]Pstate_KV,
	why: [^]u8,
	why_cap: c.size_t,
) -> bool {
	if len(text) > 128 * 1024 {
		pstate_why_write(why, why_cap, "file is larger than 128 KB")
		return false
	}
	at := 0
	for at < len(text) {
		end := strings.index_byte(text[at:], '\n')
		line: string
		if end < 0 {
			line = text[at:]
			at = len(text)
		} else {
			line = text[at : at + end]
			at += end + 1
		}
		if len(line) > 128 * 1024 {
			pstate_why_write(why, why_cap, "line too long")
			return false
		}
		t := pstate_trim(line)
		if len(t) == 0 || t[0] == '#' {
			continue
		}
		eq := strings.index_byte(t, '=')
		if eq < 0 {
			pstate_why_write(why, why_cap, "not a portable save state (line without '=')")
			return false
		}
		k := pstate_trim(t[:eq])
		v := pstate_trim(t[eq + 1 :])
		if k == "checksum" {
			rest: string
			if at < len(text) {
				rest = text[at:]
			}
			if len(pstate_trim(rest)) > 0 {
				pstate_why_write(why, why_cap, "data after the checksum")
				return false
			}
			return true
		}
		append(kv, Pstate_KV{key = k, value = v})
	}
	pstate_why_write(why, why_cap, "no checksum (file is truncated?)")
	return false
}

@(export)
pstate_blob_check :: proc "c" (text: cstring, why: [^]u8, why_cap: c.size_t) -> c.bool {
	context = runtime.default_context()
	text_str := ""
	if text != nil {
		text_str = string(text)
	}
	kv: [dynamic]Pstate_KV
	defer delete(kv)
	if !pstate_lines_of(text_str, &kv, why, why_cap) {
		return false
	}
	binary: int = 0
	for pair in kv {
		if pair.key == "savedata" {
			hex_len := len(pair.value)
			if hex_len != 2 * 0xA94 && hex_len != 2 * 0xB134 {
				pstate_why_write(why, why_cap, "field savedata has the wrong size")
				return false
			}
			binary += hex_len / 2
		} else if size, ok := pstate_blob_field_size(pair.key); ok && pair.key != "savedata" {
			if len(pair.value) != 2 * size {
				msg := strings.concatenate({ "field ", pair.key, " has the wrong size" }, context.temp_allocator)
				pstate_why_write(why, why_cap, msg)
				return false
			}
			binary += size
		} else if pstate_is_text_key(pair.key) {
			if len(pair.value) > PSTATE_MAX_TEXT {
				msg := strings.concatenate({ "field ", pair.key, " is too long" }, context.temp_allocator)
				pstate_why_write(why, why_cap, msg)
				return false
			}
		} else {
			msg := strings.concatenate({ "unknown field ", pair.key }, context.temp_allocator)
			pstate_why_write(why, why_cap, msg)
			return false
		}
	}
	expect := 0xB134 + 16 + 4 + 20 + 220
	if binary > expect {
		pstate_why_write(why, why_cap, "too much binary data")
		return false
	}
	pstate_why_clear(why, why_cap)
	return true
}

read_u32 :: proc(blob: [^]u8, at: int) -> u32 {
	return u32(blob[at]) | u32(blob[at + 1]) << 8 | u32(blob[at + 2]) << 16 | u32(blob[at + 3]) << 24
}

read_store_u32 :: proc(out: [^]u8, cap: int, at: ^int, v: u32) -> bool {
	if at^ + 4 > cap {
		return false
	}
	out[at^] = u8(v)
	out[at^ + 1] = u8(v >> 8)
	out[at^ + 2] = u8(v >> 16)
	out[at^ + 3] = u8(v >> 24)
	at^ += 4
	return true
}

read_store_i32 :: proc(out: [^]u8, cap: int, at: ^int, v: i32) -> bool {
	return read_store_u32(out, cap, at, transmute(u32)v)
}

read_store_f32 :: proc(out: [^]u8, cap: int, at: ^int, v: f32) -> bool {
	return read_store_u32(out, cap, at, transmute(u32)v)
}

read_store_span :: proc(out: [^]u8, cap: int, at: ^int, src: [^]u8, n: int) -> bool {
	if n < 0 || !read_store_u32(out, cap, at, u32(n)) {
		return false
	}
	if n == 0 {
		return true
	}
	if src == nil || at^ + n > cap {
		return false
	}
	for i in 0 ..< n {
		out[at^ + i] = src[i]
	}
	at^ += n
	return true
}

read_soft :: proc(out: [^]u8, cap: int, out_n: ^c.int, msg: [^]u8) -> bool {
	n := 0
	if msg != nil {
		for n < 512 && msg[n] != 0 {
			n += 1
		}
	}
	at := 0
	if !read_store_u32(out, cap, &at, u32(n)) {
		return false
	}
	if n > 0 && !read_store_span_raw(out, cap, &at, msg, n) {
		return false
	}
	out_n^ = c.int(at)
	return true
}

read_store_span_raw :: proc(out: [^]u8, cap: int, at: ^int, src: [^]u8, n: int) -> bool {
	if n == 0 {
		return true
	}
	if src == nil || at^ + n > cap {
		return false
	}
	for i in 0 ..< n {
		out[at^ + i] = src[i]
	}
	at^ += n
	return true
}

read_find :: proc(blob: [^]u8, key_at, key_n: []int, pairs: int, want: string) -> int {
	raw := ([^]u8)(cast(uintptr)cast(rawptr)raw_data(want))
	for i in 0 ..< pairs {
		if key_n[i] != len(want) {
			continue
		}
		match := true
		for k in 0 ..< len(want) {
			if blob[key_at[i] + k] != raw[k] {
				match = false
			}
		}
		if match {
			return i
		}
	}
	return -1
}

read_span :: proc(blob: [^]u8, val_at, val_n: []int, idx: int) -> ([^]u8, int) {
	if idx < 0 {
		return nil, 0
	}
	return cast([^]u8)cast(rawptr)(uintptr(blob) + uintptr(val_at[idx])), val_n[idx]
}

read_req_int :: proc(blob: [^]u8, val_at, val_n: []int, idx: int, lo, hi: i64, dst: ^i32, why: [^]u8, why_cap: int, key: string) -> int {
	if idx < 0 || val_n[idx] < 0 {
		libc.snprintf(why, uint(why_cap), "missing or invalid %s", cast(cstring)cast(rawptr)raw_data(key))
		return 0
	}
	if val_n[idx] >= 512 {
		return -1
	}
	tmp: [512]u8
	n := val_n[idx]
	src, _ := read_span(blob, val_at, val_n, idx)
	for i in 0 ..< n {
		tmp[i] = src[i]
	}
	tmp[n] = 0
	value: c.longlong
	pok, bad: c.int
	pstate_parse_int(&tmp[0], c.int(n), &value, &pok, &bad)
	if bad != 0 {
		return -1
	}
	if pok == 0 || i64(value) < lo || i64(value) > hi {
		libc.snprintf(why, uint(why_cap), "missing or invalid %s", cast(cstring)cast(rawptr)raw_data(key))
		return 0
	}
	dst^ = i32(value)
	return 1
}

@(export)
pstate_read :: proc(text: [^]u8, n: c.int, out: [^]u8, out_cap: c.int, out_n, ok, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if ok != nil {
		ok^ = 0
	}
	if out_n != nil {
		out_n^ = 0
	}
	if fail == nil || ok == nil || out_n == nil || out == nil || out_cap < 256 || n < 0 || (n > 0 && text == nil) {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	why: [256]u8
	ck: [64]u8
	body_n, pair_count, lines_ok, lines_fail: c.int
	block: [256 * 1024]u8
	blob := cast([^]u8)&block[0]
	pstate_lines(text, n, &body_n, &why[0], 256, &ck[0], 64, &pair_count, blob, 256 * 1024, &lines_ok, &lines_fail)
	if lines_fail != 0 {
		fail^ = 1
		return
	}
	if lines_ok == 0 {
		if !read_soft(out, int(out_cap), out_n, &why[0]) {
			fail^ = 1
		}
		return
	}
	sum := pstate_crc32(text, c.size_t(body_n), 0)
	want: [32]u8
	wrote := libc.snprintf(&want[0], 32, "crc32:%08X", c.uint(sum))
	same := wrote > 0
	if same {
		for i in 0 ..< int(wrote) {
			if ck[i] != want[i] {
				same = false
			}
		}
		if ck[wrote] != 0 {
			same = false
		}
	}
	if !same {
		libc.snprintf(&why[0], 256, "checksum mismatch (file was changed or damaged)")
		if !read_soft(out, int(out_cap), out_n, &why[0]) {
			fail^ = 1
		}
		return
	}
	blob_why: [256]u8
	if pstate_blob_check(cast(cstring)cast(rawptr)text, &blob_why[0], 256) == false {
		if !read_soft(out, int(out_cap), out_n, &blob_why[0]) {
			fail^ = 1
		}
		return
	}
	if pair_count < 0 || pair_count > 256 {
		fail^ = 1
		return
	}
	key_at, key_n, val_at, val_n: [256]int
	cursor := 0
	limit := 256 * 1024
	for i in 0 ..< int(pair_count) {
		if cursor + 4 > limit {
			fail^ = 1
			return
		}
		kn := int(read_u32(blob, cursor))
		cursor += 4
		if kn < 0 || cursor + kn + 4 > limit {
			fail^ = 1
			return
		}
		key_at[i] = cursor
		key_n[i] = kn
		cursor += kn
		vn := int(read_u32(blob, cursor))
		cursor += 4
		if vn < 0 || cursor + vn > limit {
			fail^ = 1
			return
		}
		val_at[i] = cursor
		val_n[i] = vn
		cursor += vn
	}
	for i in 0 ..< int(pair_count) {
		for j in 0 ..< i {
			if key_n[i] != key_n[j] {
				continue
			}
			dup := true
			for k in 0 ..< key_n[i] {
				if blob[key_at[i] + k] != blob[key_at[j] + k] {
					dup = false
				}
			}
			if dup {
				src := cast(cstring)cast(rawptr)(uintptr(blob) + uintptr(key_at[i]))
				libc.snprintf(&why[0], 256, "field %.*s appears twice", c.int(key_n[i]), src)
				if !read_soft(out, int(out_cap), out_n, &why[0]) {
					fail^ = 1
				}
				return
			}
		}
	}
	keys := key_at[:]
	kns := key_n[:]
	format_i := read_find(blob, keys, kns, int(pair_count), "format")
	if format_i < 0 || val_n[format_i] < 0 || val_n[format_i] >= 512 {
		msg := "not a portable save state"
		libc.snprintf(&why[0], 256, "%s", cast(cstring)cast(rawptr)raw_data(msg))
		if format_i >= 0 && val_n[format_i] >= 512 {
			fail^ = 1
			return
		}
		if !read_soft(out, int(out_cap), out_n, &why[0]) {
			fail^ = 1
		}
		return
	}
	fmt_tmp: [512]u8
	fmt_src, fmt_n := read_span(blob, val_at[:], val_n[:], format_i)
	for i in 0 ..< fmt_n {
		fmt_tmp[i] = fmt_src[i]
	}
	fmt_tmp[fmt_n] = 0
	fmt_value: c.longlong
	fmt_ok, fmt_bad: c.int
	pstate_parse_int(&fmt_tmp[0], c.int(fmt_n), &fmt_value, &fmt_ok, &fmt_bad)
	if fmt_bad != 0 {
		fail^ = 1
		return
	}
	if fmt_ok == 0 {
		libc.snprintf(&why[0], 256, "not a portable save state")
		if !read_soft(out, int(out_cap), out_n, &why[0]) {
			fail^ = 1
		}
		return
	}
	if i64(fmt_value) != 1 {
		libc.snprintf(&why[0], 256, "format version %lld (this build reads version %d)", fmt_value, c.int(1))
		if !read_soft(out, int(out_cap), out_n, &why[0]) {
			fail^ = 1
		}
		return
	}
	format := i32(fmt_value)
	title_version: i32 = 0
	controller: i32 = 0
	file_slot: i32 = 0
	world: i32 = 0
	course: i32 = 0
	section: i32 = 0
	node: i32 = -1
	start_point: i32 = 0
	start_room: i32 = 0
	layer: i32 = -1
	room: i32 = 0
	angle_y: i32 = 0
	player_proc: i32 = -1
	ship_angle_y: i32 = 0
	date: i32 = 0
	on_ship: i32 = 0
	has_ship: i32 = 0
	pos: [3]f32
	ship: [3]f32
	time: f32 = 0
	vats := val_at[:]
	vns := val_n[:]
	ctrl_i := read_find(blob, keys, kns, int(pair_count), "controller")
	if ctrl_i >= 0 {
		step := read_req_int(blob, vats, vns, ctrl_i, 0, 3, &controller, &why[0], 256, "controller")
		if step < 0 {
			fail^ = 1
			return
		}
		if step == 0 {
			if !read_soft(out, int(out_cap), out_n, &why[0]) {
				fail^ = 1
			}
			return
		}
	}
	place_i := read_find(blob, keys, kns, int(pair_count), "place")
	title_i := read_find(blob, keys, kns, int(pair_count), "title_id")
	hash_i := read_find(blob, keys, kns, int(pair_count), "game_hash")
	runtime_i := read_find(blob, keys, kns, int(pair_count), "runtime")
	created_i := read_find(blob, keys, kns, int(pair_count), "created")
	name_i := read_find(blob, keys, kns, int(pair_count), "player_name")
	stage_i := read_find(blob, keys, kns, int(pair_count), "stage")
	savedata_n := 0
	savedata_raw: [0xB134]u8
	hd_player: [16]u8
	hd_status: [4]u8
	hd_event: [20]u8
	hd_map: [220]u8
	hd_player_n, hd_status_n, hd_event_n, hd_map_n := 0, 0, 0, 0
	if place_i >= 0 {
		place_src, place_n := read_span(blob, vats, vns, place_i)
		if !pstate_text_eq(place_src, place_n, "course") && !pstate_text_eq(place_src, place_n, "map") {
			libc.snprintf(&why[0], 256, "invalid place")
			if !read_soft(out, int(out_cap), out_n, &why[0]) {
				fail^ = 1
			}
			return
		}
		step := read_req_int(blob, vats, vns, read_find(blob, keys, kns, int(pair_count), "title_version"), 0, 0xFFFF, &title_version, &why[0], 256, "title_version")
		if step > 0 {
			step = read_req_int(blob, vats, vns, read_find(blob, keys, kns, int(pair_count), "file_slot"), 0, 2, &file_slot, &why[0], 256, "file_slot")
		}
		if step > 0 {
			step = read_req_int(blob, vats, vns, read_find(blob, keys, kns, int(pair_count), "world"), 0, 8, &world, &why[0], 256, "world")
		}
		if step > 0 {
			step = read_req_int(blob, vats, vns, read_find(blob, keys, kns, int(pair_count), "course"), -1, 255, &course, &why[0], 256, "course")
		}
		if step < 0 {
			fail^ = 1
			return
		}
		if step == 0 {
			if !read_soft(out, int(out_cap), out_n, &why[0]) {
				fail^ = 1
			}
			return
		}
		if pstate_text_eq(place_src, place_n, "course") {
			pos_i := read_find(blob, keys, kns, int(pair_count), "player_pos")
			got := read_floats(blob, vats, vns, pos_i, pos[:])
			if got < 0 {
				fail^ = 1
				return
			}
			if got == 0 {
				libc.snprintf(&why[0], 256, "missing or invalid player_pos")
				if !read_soft(out, int(out_cap), out_n, &why[0]) {
					fail^ = 1
				}
				return
			}
		} else {
			step = read_req_int(blob, vats, vns, read_find(blob, keys, kns, int(pair_count), "section"), 0, 1, &section, &why[0], 256, "section")
			if step > 0 {
				step = read_req_int(blob, vats, vns, read_find(blob, keys, kns, int(pair_count), "node"), 0, 255, &node, &why[0], 256, "node")
			}
			if step < 0 {
				fail^ = 1
				return
			}
			if step == 0 {
				if !read_soft(out, int(out_cap), out_n, &why[0]) {
					fail^ = 1
				}
				return
			}
		}
		_, stage_n := read_span(blob, vats, vns, stage_i)
		if stage_i < 0 || stage_n == 0 || stage_n > 128 {
			libc.snprintf(&why[0], 256, "missing or invalid stage")
			if !read_soft(out, int(out_cap), out_n, &why[0]) {
				fail^ = 1
			}
			return
		}
		save_i := read_find(blob, keys, kns, int(pair_count), "savedata")
		decoded := read_unhex(blob, vats, vns, save_i, &savedata_raw[0], 0xB134, &savedata_n)
		if decoded < 0 {
			fail^ = 1
			return
		}
		if decoded == 0 || savedata_n != 0xB134 {
			libc.snprintf(&why[0], 256, "missing or invalid savedata")
			if !read_soft(out, int(out_cap), out_n, &why[0]) {
				fail^ = 1
			}
			return
		}
		if int(savedata_raw[7]) != int(file_slot) {
			libc.snprintf(&why[0], 256, "save file does not match this state")
			if !read_soft(out, int(out_cap), out_n, &why[0]) {
				fail^ = 1
			}
			return
		}
		if pstate_nsmbu_savedata_ok(&savedata_raw[0], c.size_t(savedata_n)) == false {
			libc.snprintf(&why[0], 256, "save data checksum mismatch")
			if !read_soft(out, int(out_cap), out_n, &why[0]) {
				fail^ = 1
			}
			return
		}
	} else {
		step := read_req_int(blob, vats, vns, read_find(blob, keys, kns, int(pair_count), "title_version"), 0, 0xFFFF, &title_version, &why[0], 256, "title_version")
		if step > 0 {
			step = read_req_int(blob, vats, vns, read_find(blob, keys, kns, int(pair_count), "file_slot"), 0, 2, &file_slot, &why[0], 256, "file_slot")
		}
		if step > 0 {
			step = read_req_int(blob, vats, vns, read_find(blob, keys, kns, int(pair_count), "start_point"), -32768, 32767, &start_point, &why[0], 256, "start_point")
		}
		if step > 0 {
			step = read_req_int(blob, vats, vns, read_find(blob, keys, kns, int(pair_count), "start_room"), -128, 127, &start_room, &why[0], 256, "start_room")
		}
		if step > 0 {
			step = read_req_int(blob, vats, vns, read_find(blob, keys, kns, int(pair_count), "layer"), -128, 127, &layer, &why[0], 256, "layer")
		}
		if step > 0 {
			step = read_req_int(blob, vats, vns, read_find(blob, keys, kns, int(pair_count), "room"), -128, 127, &room, &why[0], 256, "room")
		}
		if step > 0 {
			step = read_req_int(blob, vats, vns, read_find(blob, keys, kns, int(pair_count), "player_angle_y"), -32768, 65535, &angle_y, &why[0], 256, "player_angle_y")
		}
		if step > 0 {
			step = read_req_int(blob, vats, vns, read_find(blob, keys, kns, int(pair_count), "player_proc"), -1, 0xFFFF, &player_proc, &why[0], 256, "player_proc")
		}
		ship_flag: i32
		has_flag: i32
		if step > 0 {
			step = read_req_int(blob, vats, vns, read_find(blob, keys, kns, int(pair_count), "on_ship"), 0, 1, &ship_flag, &why[0], 256, "on_ship")
		}
		if step > 0 {
			step = read_req_int(blob, vats, vns, read_find(blob, keys, kns, int(pair_count), "date"), 0, 0xFFFF, &date, &why[0], 256, "date")
		}
		if step > 0 {
			step = read_req_int(blob, vats, vns, read_find(blob, keys, kns, int(pair_count), "has_ship"), 0, 1, &has_flag, &why[0], 256, "has_ship")
		}
		if step > 0 {
			step = read_req_int(blob, vats, vns, read_find(blob, keys, kns, int(pair_count), "ship_angle_y"), -32768, 65535, &ship_angle_y, &why[0], 256, "ship_angle_y")
		}
		if step < 0 {
			fail^ = 1
			return
		}
		if step == 0 {
			if !read_soft(out, int(out_cap), out_n, &why[0]) {
				fail^ = 1
			}
			return
		}
		on_ship = ship_flag
		has_ship = has_flag
		ship_i := read_find(blob, keys, kns, int(pair_count), "ship_pos")
		got := read_floats(blob, vats, vns, ship_i, ship[:])
		if got < 0 {
			fail^ = 1
			return
		}
		if got == 0 {
			libc.snprintf(&why[0], 256, "missing or invalid ship_pos")
			if !read_soft(out, int(out_cap), out_n, &why[0]) {
				fail^ = 1
			}
			return
		}
		if on_ship != 0 && has_ship == 0 {
			libc.snprintf(&why[0], 256, "on_ship without has_ship")
			if !read_soft(out, int(out_cap), out_n, &why[0]) {
				fail^ = 1
			}
			return
		}
		pos_i := read_find(blob, keys, kns, int(pair_count), "player_pos")
		got = read_floats(blob, vats, vns, pos_i, pos[:])
		if got < 0 {
			fail^ = 1
			return
		}
		if got == 0 {
			libc.snprintf(&why[0], 256, "missing or invalid player_pos")
			if !read_soft(out, int(out_cap), out_n, &why[0]) {
				fail^ = 1
			}
			return
		}
		time_i := read_find(blob, keys, kns, int(pair_count), "time_of_day")
		one: [1]f32
		got = read_floats(blob, vats, vns, time_i, one[:])
		if got < 0 {
			fail^ = 1
			return
		}
		if got == 0 {
			libc.snprintf(&why[0], 256, "missing or invalid time_of_day")
			if !read_soft(out, int(out_cap), out_n, &why[0]) {
				fail^ = 1
			}
			return
		}
		time = one[0]
		_, stage_n := read_span(blob, vats, vns, stage_i)
		if stage_i < 0 || stage_n == 0 || stage_n > 7 {
			libc.snprintf(&why[0], 256, "missing or invalid stage")
			if !read_soft(out, int(out_cap), out_n, &why[0]) {
				fail^ = 1
			}
			return
		}
		if !read_one_blob(blob, vats, vns, keys, kns, int(pair_count), "savedata", &savedata_raw[0], 0xA94, &savedata_n, &why[0]) {
			if why[0] == 0 {
				fail^ = 1
			} else if !read_soft(out, int(out_cap), out_n, &why[0]) {
				fail^ = 1
			}
			return
		}
		if !read_one_blob(blob, vats, vns, keys, kns, int(pair_count), "hd_player", &hd_player[0], 16, &hd_player_n, &why[0]) ||
			!read_one_blob(blob, vats, vns, keys, kns, int(pair_count), "hd_status", &hd_status[0], 4, &hd_status_n, &why[0]) ||
			!read_one_blob(blob, vats, vns, keys, kns, int(pair_count), "hd_event", &hd_event[0], 20, &hd_event_n, &why[0]) ||
			!read_one_blob(blob, vats, vns, keys, kns, int(pair_count), "hd_map", &hd_map[0], 220, &hd_map_n, &why[0]) {
			if why[0] == 0 {
				fail^ = 1
			} else if !read_soft(out, int(out_cap), out_n, &why[0]) {
				fail^ = 1
			}
			return
		}
		flag: c.int
		pstate_savedata_ok(&savedata_raw[0], c.size_t(savedata_n), &flag)
		if flag == 0 {
			libc.snprintf(&why[0], 256, "save data checksum mismatch")
			if !read_soft(out, int(out_cap), out_n, &why[0]) {
				fail^ = 1
			}
			return
		}
	}
	at := 0
	cap := int(out_cap)
	built := read_store_i32(out, cap, &at, format) && read_store_i32(out, cap, &at, title_version) && read_store_i32(out, cap, &at, controller)
	built = built && read_store_i32(out, cap, &at, file_slot) && read_store_i32(out, cap, &at, world) && read_store_i32(out, cap, &at, course)
	built = built && read_store_i32(out, cap, &at, section) && read_store_i32(out, cap, &at, node)
	built = built && read_store_i32(out, cap, &at, start_point) && read_store_i32(out, cap, &at, start_room) && read_store_i32(out, cap, &at, layer)
	built = built && read_store_i32(out, cap, &at, room) && read_store_i32(out, cap, &at, angle_y) && read_store_i32(out, cap, &at, player_proc)
	built = built && read_store_i32(out, cap, &at, ship_angle_y) && read_store_i32(out, cap, &at, date) && read_store_i32(out, cap, &at, on_ship) && read_store_i32(out, cap, &at, has_ship)
	built = built && read_store_f32(out, cap, &at, pos[0]) && read_store_f32(out, cap, &at, pos[1]) && read_store_f32(out, cap, &at, pos[2])
	built = built && read_store_f32(out, cap, &at, ship[0]) && read_store_f32(out, cap, &at, ship[1]) && read_store_f32(out, cap, &at, ship[2]) && read_store_f32(out, cap, &at, time)
	built = built && read_pack_field(out, cap, &at, blob, vats, vns, title_i)
	built = built && read_pack_field(out, cap, &at, blob, vats, vns, hash_i)
	built = built && read_pack_field(out, cap, &at, blob, vats, vns, runtime_i)
	built = built && read_pack_field(out, cap, &at, blob, vats, vns, created_i)
	built = built && read_pack_field(out, cap, &at, blob, vats, vns, name_i)
	built = built && read_pack_field(out, cap, &at, blob, vats, vns, place_i)
	built = built && read_pack_field(out, cap, &at, blob, vats, vns, stage_i)
	built = built && read_store_span(out, cap, &at, &savedata_raw[0], savedata_n)
	built = built && read_store_span(out, cap, &at, &hd_player[0], hd_player_n)
	built = built && read_store_span(out, cap, &at, &hd_status[0], hd_status_n)
	built = built && read_store_span(out, cap, &at, &hd_event[0], hd_event_n)
	built = built && read_store_span(out, cap, &at, &hd_map[0], hd_map_n)
	if !built {
		fail^ = 1
		return
	}
	out_n^ = c.int(at)
	ok^ = 1
}

read_pack_field :: proc(out: [^]u8, cap: int, at: ^int, blob: [^]u8, val_at, val_n: []int, idx: int) -> bool {
	src, n := read_span(blob, val_at, val_n, idx)
	return read_store_span(out, cap, at, src, n)
}

read_floats :: proc(blob: [^]u8, val_at, val_n: []int, idx: int, dst: []f32) -> int {
	if idx < 0 || val_n[idx] < 0 {
		return 0
	}
	if val_n[idx] >= 4096 {
		return -1
	}
	tmp: [4096]u8
	src, n := read_span(blob, val_at, val_n, idx)
	for i in 0 ..< n {
		tmp[i] = src[i]
	}
	tmp[n] = 0
	pok, bad: c.int
	pstate_parse_floats(&tmp[0], c.int(n), c.int(len(dst)), cast([^]f32)raw_data(dst), &pok, &bad)
	if bad != 0 {
		return -1
	}
	if pok == 0 {
		return 0
	}
	return 1
}

read_unhex :: proc(blob: [^]u8, val_at, val_n: []int, idx: int, dst: [^]u8, dst_cap: int, got_n: ^int) -> int {
	if idx < 0 {
		return 0
	}
	src, n := read_span(blob, val_at, val_n, idx)
	mode, got, bad: c.int
	pstate_unhex(src, c.int(n), dst, c.int(dst_cap), &got, &mode, &bad)
	if bad != 0 {
		return -1
	}
	if mode != 0 {
		return 0
	}
	got_n^ = int(got)
	return 1
}

read_one_blob :: proc(blob: [^]u8, val_at, val_n, key_at, key_n: []int, pairs: int, key: string, dst: [^]u8, want: int, got_n: ^int, why: [^]u8) -> bool {
	idx := read_find(blob, key_at, key_n, pairs, key)
	decoded := read_unhex(blob, val_at, val_n, idx, dst, want, got_n)
	if decoded < 0 {
		why[0] = 0
		return false
	}
	if decoded == 0 || got_n^ != want {
		libc.snprintf(why, 256, "missing or invalid %s", cast(cstring)cast(rawptr)raw_data(key))
		return false
	}
	return true
}
