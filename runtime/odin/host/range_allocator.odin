package host

import "base:intrinsics"
import "core:c"

@(private = "file")
range_allocate_copy_in :: proc(
	count: c.int,
	off, len, seq: [^]u64,
	dst_off, dst_len, dst_seq: [^]u64,
) {
	for i in 0 ..< count {
		dst_off[i] = off[i]
		dst_len[i] = len[i]
		dst_seq[i] = seq[i]
	}
}

@(private = "file")
range_allocate_fail :: proc(
	count: c.int,
	off, len, seq: [^]u64,
	used: u64,
	out_offset, out_used: ^u64,
	new_off, new_len, new_seq: [^]u64,
	new_count: ^c.int,
) {
	range_allocate_copy_in(count, off, len, seq, new_off, new_len, new_seq)
	new_count^ = count
	out_offset^ = ~u64(0)
	out_used^ = used
}

@(export)
gfx_range_allocate :: proc(
	count: c.int,
	off, len, seq: [^]u64,
	size: u64,
	used: u64,
	out_offset, out_used: ^u64,
	new_off, new_len, new_seq: [^]u64,
	new_cap: c.int,
	new_count: ^c.int,
) {
	if out_offset == nil || out_used == nil || new_count == nil {
		return
	}
	if size == 0 {
		range_allocate_fail(
			count,
			off,
			len,
			seq,
			used,
			out_offset,
			out_used,
			new_off,
			new_len,
			new_seq,
			new_count,
		)
		return
	}

	found := false
	best_i: c.int = -1
	best_len: u64 = 0
	best_seq: u64 = 0
	for i in 0 ..< count {
		l := len[i]
		if l < size {
			continue
		}
		s := seq[i]
		if !found || l < best_len || (l == best_len && s < best_seq) {
			found = true
			best_i = i
			best_len = l
			best_seq = s
		}
	}
	if !found {
		range_allocate_fail(
			count,
			off,
			len,
			seq,
			used,
			out_offset,
			out_used,
			new_off,
			new_len,
			new_seq,
			new_count,
		)
		return
	}

	chosen_off := off[best_i]
	chosen_len := len[best_i]

	max_seq: u64 = 0
	for i in 0 ..< count {
		if seq[i] > max_seq {
			max_seq = seq[i]
		}
	}

	new_n: c.int = count - 1
	if chosen_len > size {
		new_n = count
	}
	if new_cap < new_n {
		return
	}

	w: c.int = 0
	for i in 0 ..< count {
		if i == best_i {
			continue
		}
		new_off[w] = off[i]
		new_len[w] = len[i]
		new_seq[w] = seq[i]
		w += 1
	}
	if chosen_len > size {
		rem_seq: u64 = 0
		if count != 0 {
			rem_seq = max_seq + 1
		}
		new_off[w] = chosen_off + size
		new_len[w] = chosen_len - size
		new_seq[w] = rem_seq
		w += 1
	}

	new_count^ = w
	out_offset^ = chosen_off
	out_used^ = used + size
}

@(private = "file")
range_release_copy_pass :: proc(
	count: c.int,
	off, len, seq: [^]u64,
	used: u64,
	out_used: ^u64,
	new_off, new_len, new_seq: [^]u64,
	new_count: ^c.int,
) {
	if count != 0 {
		range_allocate_copy_in(count, off, len, seq, new_off, new_len, new_seq)
	}
	new_count^ = count
	out_used^ = used
}

@(export)
gfx_range_release :: proc(
	count: c.int,
	off, len, seq: [^]u64,
	rel_off: u64,
	rel_size: u64,
	used: u64,
	out_used: ^u64,
	new_off, new_len, new_seq: [^]u64,
	new_cap: c.int,
	new_count: ^c.int,
) {
	if out_used == nil || new_count == nil {
		return
	}
	if rel_size == 0 {
		range_release_copy_pass(
			count,
			off,
			len,
			seq,
			used,
			out_used,
			new_off,
			new_len,
			new_seq,
			new_count,
		)
		return
	}

	co_off := rel_off
	co_size := rel_size
	drop_next := false
	drop_prev := false
	next_i: c.int = -1
	prev_i: c.int = -1

	for i in 0 ..< count {
		o := off[i]
		if o >= rel_off {
			if next_i < 0 || o < off[next_i] {
				next_i = i
			}
		}
	}
	if next_i >= 0 && off[next_i] == rel_off + rel_size {
		co_size += len[next_i]
		drop_next = true
	}

	for i in 0 ..< count {
		if drop_next && i == next_i {
			continue
		}
		o := off[i]
		if o < co_off {
			if prev_i < 0 || o > off[prev_i] {
				prev_i = i
			}
		}
	}
	if prev_i >= 0 && off[prev_i] + len[prev_i] == co_off {
		co_off = off[prev_i]
		co_size += len[prev_i]
		drop_prev = true
	}

	max_seq: u64 = 0
	for i in 0 ..< count {
		if seq[i] > max_seq {
			max_seq = seq[i]
		}
	}

	new_n: c.int = count + 1
	if drop_next {
		new_n -= 1
	}
	if drop_prev {
		new_n -= 1
	}
	if new_cap < new_n {
		return
	}

	w: c.int = 0
	for i in 0 ..< count {
		if drop_next && i == next_i {
			continue
		}
		if drop_prev && i == prev_i {
			continue
		}
		new_off[w] = off[i]
		new_len[w] = len[i]
		new_seq[w] = seq[i]
		w += 1
	}

	co_seq: u64 = 0
	if count != 0 {
		co_seq = max_seq + 1
	}
	new_off[w] = co_off
	new_len[w] = co_size
	new_seq[w] = co_seq
	w += 1

	new_count^ = w
	out_used^ = used - rel_size
}

@(export)
gfx_range_reset :: proc(
	capacity: u64,
	out_used, out_capacity: ^u64,
	new_off, new_len, new_seq: [^]u64,
	new_cap: c.int,
	new_count: ^c.int,
) {
	if out_used == nil || out_capacity == nil || new_count == nil {
		return
	}
	out_used^ = 0
	out_capacity^ = capacity
	if capacity == 0 {
		new_count^ = 0
		return
	}
	if new_cap < 1 {
		return
	}
	new_off[0] = 0
	new_len[0] = capacity
	new_seq[0] = 0
	new_count^ = 1
}

@(export)
gfx_buf_key_hash :: proc(addr, kind: u32, params: u64, extra: u32, out: ^u64) {
	if out == nil {
		return
	}
	base := (u64(kind) << 32) | u64(addr)
	h, _ := intrinsics.overflow_mul(base, 0x9E3779B97F4A7C15)
	shifted := u64(extra) << 17
	sum, _ := intrinsics.overflow_add(params, shifted)
	term, _ := intrinsics.overflow_mul(sum, 0xC2B2AE3D27D4EB4F)
	h ~= term
	out^ = h ~ (h >> 29)
}

@(export)
gfx_buf_key_eq :: proc(
	addr, kind: u32,
	params: u64,
	extra: u32,
	other_addr, other_kind: u32,
	other_params: u64,
	other_extra: u32,
	out: ^c.bool,
) {
	if out == nil {
		return
	}
	out^ =
		addr == other_addr &&
		kind == other_kind &&
		params == other_params &&
		extra == other_extra
}

@(export)
gfx_buf_round :: proc(n: u64, out: ^u64) {
	if out == nil {
		return
	}
	k_align :: u64(256)
	v := n
	if v < 16 {
		v = 16
	}
	out^ = ((v + k_align - 1) / k_align) * k_align
}

@(export)
gfx_buf_verify :: proc(
	expected, have: [^]u8,
	n: c.uint,
	raced: c.bool,
	out_ok: ^c.bool,
	out_diff: ^c.uint,
) {
	if out_ok == nil || out_diff == nil {
		return
	}
	if n == 0 {
		out_ok^ = true
		out_diff^ = 0
		return
	}
	if expected == nil || have == nil {
		out_ok^ = false
		out_diff^ = 0
		return
	}
	for i in 0 ..< int(n) {
		if expected[c.uint(i)] != have[c.uint(i)] {
			if raced {
				out_ok^ = true
				out_diff^ = 0
			} else {
				out_ok^ = false
				out_diff^ = c.uint(i)
			}
			return
		}
	}
	out_ok^ = true
	out_diff^ = 0
}

@(export)
gfx_buf_note_write :: proc(
	frame: u64,
	upload_frame: u64,
	churn: u32,
	backoffs: u32,
	until: u64,
	out_churn: ^u32,
	out_backoffs: ^u32,
	out_until: ^u64,
	out_dynamic: ^c.bool,
) {
	if out_churn == nil || out_backoffs == nil || out_until == nil || out_dynamic == nil {
		return
	}
	k_max_backoff :: u64(2048)
	k_churn_frames :: u64(4)
	k_churn_limit :: u32(3)
	k_first_backoff :: u64(64)

	age := frame - upload_frame
	bo := backoffs
	if age > k_max_backoff {
		bo = 0
	}
	ch := u32(1)
	if age <= k_churn_frames {
		ch = churn + 1
	}
	if ch < k_churn_limit {
		out_churn^ = ch
		out_backoffs^ = bo
		out_until^ = until
		out_dynamic^ = false
		return
	}
	shifts := bo
	if shifts > 16 {
		shifts = 16
	}
	step := k_first_backoff
	for _ in 0 ..< int(shifts) {
		step *= 2
	}
	add := step
	if add > k_max_backoff {
		add = k_max_backoff
	}
	out_churn^ = 0
	out_backoffs^ = bo + 1
	out_until^ = frame + add
	out_dynamic^ = true
}

@(export)
gfx_buf_resident_target :: proc(budget: u64, out: ^u64) {
	if out == nil {
		return
	}
	out^ = budget / 4 * 3
}

@(export)
gfx_buf_sweep :: proc(over: c.bool, frame, last_sweep: u64, out: ^c.bool) {
	if out == nil {
		return
	}
	out^ = over == true || frame - last_sweep >= 64
}

@(export)
gfx_buf_classify :: proc(
	inserted, valid, epoch_ok, fits, current_ok: c.bool,
	out: ^c.int,
) {
	if out == nil {
		return
	}
	if inserted == true {
		out^ = 1
		return
	}
	if valid == false {
		out^ = 1
		return
	}
	if epoch_ok == false {
		out^ = 2
		return
	}
	if fits == false {
		out^ = 4
		return
	}
	if current_ok == false {
		out^ = 3
		return
	}
	out^ = 0
}

@(export)
gfx_buf_bypass_or_miss :: proc(frame, until: u64, out: ^c.int) {
	if out == nil {
		return
	}
	if frame < until {
		out^ = 2
	} else {
		out^ = 1
	}
}

@(export)
gfx_buf_memo_slot :: proc(addr: u32, out: ^u32) {
	if out == nil {
		return
	}
	out^ = (addr >> 4) & 31
}

@(export)
gfx_buf_over_budget :: proc(resident, budget: u64, pressure: c.bool, out: ^c.bool) {
	if out == nil {
		return
	}
	out^ = resident > budget || pressure == true
}

@(export)
gfx_buf_lru_candidate :: proc(valid: c.bool, last_use, frame: u64, out: ^c.bool) {
	if out == nil {
		return
	}
	out^ = valid == true && last_use < frame
}

@(export)
gfx_buf_under_target :: proc(resident, target: u64, out: ^c.bool) {
	if out == nil {
		return
	}
	out^ = resident <= target
}

@(export)
gfx_buf_lru_order :: proc(count: c.int, last_use: [^]u64, order: [^]c.int) {
	if count <= 0 || last_use == nil || order == nil {
		return
	}
	for i in 0 ..< count {
		order[i] = c.int(i)
	}
	for i in 1 ..< count {
		j := i
		for j > 0 {
			a := order[j]
			b := order[j - 1]
			a_lu := last_use[a]
			b_lu := last_use[b]
			if a_lu < b_lu || (a_lu == b_lu && a < b) {
				order[j], order[j - 1] = order[j - 1], order[j]
				j -= 1
			} else {
				break
			}
		}
	}
}

@(export)
gfx_buf_idle :: proc(last_use, frame, until: u64, out: ^c.bool) {
	if out == nil {
		return
	}
	k_idle_frames :: u64(1800)
	sum, _ := intrinsics.overflow_add(last_use, k_idle_frames)
	out^ = sum < frame && frame >= until
}

@(export)
gfx_buf_current :: proc(
	seq: u64,
	checked: u64,
	changed: c.bool,
	out_ok: ^c.bool,
	out_checked: ^u64,
) {
	if out_ok == nil || out_checked == nil {
		return
	}
	if seq == checked {
		out_ok^ = true
		out_checked^ = checked
		return
	}
	if changed {
		out_ok^ = false
		out_checked^ = checked
		return
	}
	out_ok^ = true
	out_checked^ = seq
}