package host

import "core:c"

@(export)
game_lang_name :: proc(language: c.int, out: ^cstring) {
	if out == nil {
		return
	}
	names := [?]string{
		"Japanese", "English", "French", "German", "Italian", "Spanish",
		"Chinese", "Korean", "Dutch", "Portuguese", "Russian", "Chinese (Taiwan)",
	}
	if language < 0 || language >= len(names) {
		out^ = "?"
		return
	}
	out^ = cast(cstring)raw_data(names[language])
}

@(export)
game_lang_usable :: proc(language: c.int, carried: c.bool, out: ^c.int) {
	if out == nil {
		return
	}
	if carried == true {
		out^ = language
		return
	}
	out^ = 1
}

@(export)
game_lang_choose :: proc(language: c.int, carried: c.bool, out: ^c.int) {
	game_lang_usable(language, carried, out)
}
