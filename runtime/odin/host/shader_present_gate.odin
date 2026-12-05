package host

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