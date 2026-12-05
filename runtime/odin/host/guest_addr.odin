package host

import "core:c"

GuestSpan :: struct {
	start: c.uint32_t,
	end:   c.uint32_t,
}

@(export)
guest_code_valid_odin :: proc(addr, lo, hi: c.uint32_t, ranges: [^]GuestSpan, count: c.uint, out: ^c.int) {
	if out == nil {
		return
	}
	if !((lo == 0 && hi == 0) || (lo <= addr && addr < hi)) {
		out^ = 0
		return
	}
	low := c.uint(0)
	high := count
	for low < high {
		mid := low + (high - low) / 2
		span := ranges[int(mid)]
		if addr <= span.start {
			high = mid
		} else if addr >= span.end {
			low = mid + 1
		} else {
			out^ = 0
			return
		}
	}
	out^ = 1
}

GuestMove :: struct {
	start: c.uint32_t,
	delta: c.int32_t,
}

@(export)
guest_shift_odin :: proc(steps: [^]GuestMove, n: c.uint, canon: c.uint32_t, out: ^c.uint32_t) {
	if out == nil {
		return
	}
	result := canon
	if steps != nil {
		for i in 0 ..< int(n) {
			if steps[i].start > canon {
				break
			}
			result = canon + c.uint32_t(steps[i].delta)
		}
	}
	out^ = result
}
