package host

import "core:c"

rumble_bit :: proc(pattern: [^]u8, i: u64) -> int {
	masks := [8]u8{1, 2, 4, 8, 16, 32, 64, 128}
	shift := int(i & 7)
	return 1 if (pattern[int(i >> 3)] & masks[shift]) != 0 else 0
}

@(export)
rumble_active :: proc(pro_on: c.int, pro_time: c.uint64_t, nbits: c.uint32_t, start, now: c.uint64_t, out: ^c.int) {
	if out == nil {
		return
	}
	now_u := u64(now)
	pro := pro_on != 0 && now_u - u64(pro_time) < 500000
	bits := u64(nbits)
	span := false
	if bits != 0 {
		span = now_u - u64(start) < bits * 8333
	}
	on := pro || span
	out^ = 1 if on else 0
}

@(export)
rumble_level :: proc(pro_on: c.int, pro_time: c.uint64_t, nbits: c.uint32_t, start: c.uint64_t, pattern: [^]u8, now, window: c.uint64_t, out: ^f32) {
	if out == nil {
		return
	}
	now_u := u64(now)
	pro_u := u64(pro_time)
	start_u := u64(start)
	bits := u64(nbits)
	span := u64(window)
	if pro_on != 0 && now_u - pro_u < 500000 {
		out^ = 1
		return
	}
	if bits == 0 || now_u < start_u || pattern == nil {
		out^ = 0
		return
	}
	t := now_u - start_u
	bit_us: u64 = 8333
	first := t / bit_us
	last := (t + span + bit_us - 1) / bit_us
	if last < first + 1 {
		last = first + 1
	}
	if first >= bits {
		out^ = 0
		return
	}
	on := 0
	i := first
	for i < last {
		if i >= bits {
			break
		}
		on += rumble_bit(pattern, i)
		i += 1
	}
	out^ = f32(on) / f32(last - first)
}
