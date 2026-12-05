package host

import "core:c"

@(export)
gfx_present_period_or :: proc(period_ns: i64, out: ^i64) {
	if out == nil {
		return
	}
	if period_ns < 1_000_000 {
		out^ = 16_666_667
	} else {
		out^ = period_ns
	}
}

@(export)
gfx_present_due :: proc(
	frame: u64,
	next_ns: i64,
	frame_now: u64,
	now_ns: i64,
	period_ns: i64,
	out_frame: ^u64,
	out_next: ^i64,
	out_due: ^c.bool,
) {
	if out_frame == nil || out_next == nil || out_due == nil {
		return
	}
	period := period_ns
	if period < 1_000_000 {
		period = 16_666_667
	}
	frame_out := frame
	next_out := next_ns
	if frame != frame_now {
		frame_out = frame_now
		candidate := now_ns + period
		if next_ns > candidate {
			next_out = next_ns
		} else {
			next_out = candidate
		}
	}
	out_frame^ = frame_out
	out_next^ = next_out
	out_due^ = now_ns >= next_out
}

@(export)
gfx_present_presented :: proc(now_ns: i64, period_ns: i64, out_next: ^i64) {
	if out_next == nil {
		return
	}
	period := period_ns
	if period < 1_000_000 {
		period = 16_666_667
	}
	out_next^ = now_ns + period
}

@(export)
gfx_present_missed :: proc(now_ns: i64, out_next: ^i64) {
	if out_next == nil {
		return
	}
	out_next^ = now_ns + 2_000_000
}