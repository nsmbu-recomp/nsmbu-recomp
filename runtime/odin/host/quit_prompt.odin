package host

import "core:c"

@(export)
quit_decide :: proc(confirmed, busy, game_window, gameplay, suppressed, test_answer: c.bool, out: ^c.int) {
	if out == nil {
		return
	}
	if confirmed == true {
		out^ = 0
		return
	}
	if busy == true {
		out^ = 2
		return
	}
	if game_window != true || gameplay != true {
		out^ = 0
		return
	}
	if suppressed == true && test_answer != true {
		out^ = 0
		return
	}
	out^ = 1
}

@(export)
quit_gameplay_stage :: proc(text: [^]u8, n: c.int, out: ^c.bool) {
	if out == nil {
		return
	}
	if n > 0 && text == nil {
		out^ = false
		return
	}
	out^ = c.bool(n > 0)
}
