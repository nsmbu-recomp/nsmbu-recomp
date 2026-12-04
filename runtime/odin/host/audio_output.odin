package host

import "core:c"

goal :: proc(value, target: f32, frames: u32) -> f32 {
	return frames != 0 ? target : value
}

gamepad_audible_odin :: proc(
	tv_value, tv_target: f32,
	tv_frames: u32,
	drc_value, drc_target: f32,
	drc_frames: u32,
) -> bool {
	drc_goal := goal(drc_value, drc_target, drc_frames)
	if drc_value <= 0 && drc_goal <= 0 {
		return false
	}
	tv_goal := goal(tv_value, tv_target, tv_frames)
	return !(tv_value >= 1 && tv_goal >= 1)
}

@(export)
audio_output_parse :: proc(s: cstring) -> c.int {
	if s == nil {
		return 0
	}
	if string(s) == "tv" {
		return 1
	}
	if string(s) == "gamepad" {
		return 2
	}
	return 0
}

@(export)
audio_gamepad_audible :: proc(
	tv_value, tv_target: f32,
	tv_frames: u32,
	drc_value, drc_target: f32,
	drc_frames: u32,
) -> c.bool {
	return c.bool(gamepad_audible_odin(tv_value, tv_target, tv_frames, drc_value, drc_target, drc_frames))
}

@(export)
audio_output_update :: proc(
	source: c.int,
	faders_ok: c.bool,
	tv_value, tv_target: f32,
	tv_frames: u32,
	drc_value, drc_target: f32,
	drc_frames: u32,
	play_tv, play_drc: ^c.int,
) {
	gp := gamepad_audible_odin(tv_value, tv_target, tv_frames, drc_value, drc_target, drc_frames)
	play_tv^ = c.int(source != 2)
	play_drc^ = c.int(source == 2 || (source == 0 && faders_ok && gp))
}
