package host

import "core:c"
import "core:c/libc"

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

@(export)
quit_test_answer :: proc(text: cstring, out: ^c.int) {
	if out == nil {
		return
	}
	if text == nil {
		out^ = 0
		return
	}
	if libc.strcmp(text, "quit") == 0 {
		out^ = 1
		return
	}
	if libc.strcmp(text, "cancel") == 0 {
		out^ = 2
		return
	}
	if libc.strcmp(text, "save") == 0 {
		out^ = 3
		return
	}
	out^ = 0
}
