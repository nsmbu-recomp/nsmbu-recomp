# Move one host package into Odin

The C++ `nsmbu` binary stays the process. The generated game stays the Clang library `gamecode`. An Odin body sits beside the C++ body. The C++ body returns the result until `NSMBU_ODIN_ONLY=1`.

The generated C stays in Clang. Those functions use `musttail` from `runtime/include/ppc.h`. The scheduler, the guest memory map, write-watch, and `render::Backend` stay C++ until a later package.

Cross the language boundary with C types. In Odin that is `c.bool` and `u32`.

`NSMBU_ODIN=1` (`env::ODIN`) turns the compare on. A call that agrees stays quiet. A call that disagrees logs one line that starts with `[odin] DIFFER` and lists the inputs and both results. With the variable unset, the Odin body does not run.

`NSMBU_ODIN_ONLY=1` (`env::ODIN_ONLY`) returns the Odin result and skips the C++ body. The first call of each Odin body logs one line, `[odin] ONLY <name>`. The compare stays off. A build without the Odin archive still returns the C++ result and logs nothing.

## Compare color_seed first

`gfx::seed_new_color_target` in `runtime/src/gfx/color_seed.h` returns the C++ result from `seed_new_color_target_cxx`. `runtime/odin/host/color_seed.odin` exports `gfx_seed_new_color_target`. `gfx::odin_compare_color_seed` calls both.

`runtime/src/gfx/metal/metal_surfaces.mm` is the only game caller. A Linux boot does not run this function. `color_seed_test` is the check.

A disagreement looks like this:

```text
[odin] DIFFER seed_new_color_target forRendering=1 isDepth=0 slices=1 is2d=1 compressed=0 guest=1280 x 720 tex=1920 x 1080 cpp=1 odin=0
```

The caller still receives the C++ result, unless `NSMBU_ODIN_ONLY=1`.

CMake builds `runtime/odin/host` into one `libodin_host.a` when `odin` is on `PATH`. One archive keeps a single Odin runtime. A build without `odin` still compiles. The compare then stays quiet.

Run the check:

```bash
ctest --test-dir build/debug --output-on-failure -R '^color_seed$'
```

The program prints `color_seed_test: all checks passed`. With `NSMBU_ODIN` unset, the check is quiet. The program then sets `NSMBU_ODIN=1` and expects no `[odin]` lines. It then sets `NSMBU_ODIN_ONLY=1` and expects `[odin] ONLY color_seed`.

## Compared packages

These packages keep the C++ result until `NSMBU_ODIN_ONLY=1`. `NSMBU_ODIN=1` logs only a disagreement.

| Package | Check |
| --- | --- |
| `seed_new_color_target` | `color_seed_test` |
| `clamp_res_scale`, `next_res_preset` | `res_presets_test` |
| `near_base`, `gamepad_target`, `factors` | `aspect_view_test` |
| `expand_ortho` | `aspect_view_test` |
| `expand_perspective` | `aspect_view_test` |
| `fullscreen_quad` | `aspect_view_test` |
| `framebuffer_ortho` | `aspect_view_test` |
| `screen_ortho_scale` | `aspect_view_test` |
| `screen_ortho_ranges` | `aspect_view_test` |
| `cover_min` | `aspect_view_test` |
| `cover_max` | `aspect_view_test` |
| `center_framebuffer_draw` | `aspect_view_test` |
| `scale_guest_ortho` | `aspect_view_test` |
| `place_ortho` | `aspect_view_test` |
| `OutputSelect::parse`, `gamepad_audible`, `OutputSelect::update` | `audio_output_test` |
| `crc32` | `portable_state_test` |
| `from_sdl` | `motion_test` |
| `from_dsu` | `motion_test` |
| `action_bit` | `input_map_test` |
| `action_from_id` | `input_map_test` |
| `action_id` | `input_map_test` |
| `pad_id` | `input_map_test` |
| `pad_from_id` | `input_map_test` |
| `key_id` | `input_map_test` |
| `key_from_id` | `input_map_test` |
| `key_label` | `input_map_test` |
| `action_label` | `input_map_test` |
| `pad_label` | `input_map_test` |
| `reserved_key` | `input_map_test` |
| `face_layout_label` | `input_map_test` |
| `position_pad` | `input_map_test` |
| `face_layout` | `input_map_test` |
| `apply_face_layout` | `input_map_test` |
| `pad_short_label` | `input_map_test` |
| `key_short_label` | `input_map_test` |
| `key_users` | `input_map_test` |
| `pad_users` | `input_map_test` |
| `has_conflict` | `input_map_test` |
| `conflict_count` | `input_map_test` |
| `keyboard_state` | `input_map_test` |
| `controller_state` | `input_map_test` |
| `to_json` | `input_map_test` |
| `from_json` | `input_map_test` |
| `config_to_json` | `input_map_test` |
| `config_from_json` | `input_map_test` |
| `seal_savedata` | `portable_state_test` |
| `savedata_checksum_ok` | `portable_state_test` |
| `lines_of` | `portable_state_test` |
| `unhex` | `portable_state_test` |
| `parse_floats` | `portable_state_test` |
| `parse_int` | `portable_state_test` |
| `hex` | `portable_state_test` |
| `clean` | `portable_state_test` |
| `fnum` | `portable_state_test` |
| `write` | `portable_state_test` |
| `read` | `portable_state_test` |
| `seal_nsmbu_savedata` | `portable_state_test` |
| `nsmbu_savedata_ok` | `portable_state_test` |
| `blob_check` | `portable_state_test` |
| `one_frame_budget` | `interp_pacing_test` |
| `wait_after_drop` | `interp_pacing_test` |
| `keep_window` | `interp_pacing_test` |
| `wants_holds` | `interp_pacing_test` |
| `pace_fps` | `interp_pacing_test` |
| `present_period_ns` | `interp_pacing_test` |
| `even_pacing_enabled` | `interp_pacing_test` |
| `logic_pass_elapsed` | `interp_pacing_test` |
| `skip_to` | `interp_pacing_test` |
| `slot_step_start` | `interp_pacing_test` |
| `lerp_f` | `interp_pacing_test` |
| `lerp_s16` | `interp_pacing_test` |
| `lerp_u8` | `interp_pacing_test` |
| `slerp_weights` | `interp_pacing_test` |
| `clamp_custom_fps` | `interp_pacing_test` |
| `valid_fps` | `interp_pacing_test` |
| `cap_fps` | `interp_pacing_test` |
| `clamp_dt_ns` | `interp_pacing_test` |
| `blend_t` | `interp_pacing_test` |
| `present_t` | `interp_pacing_test` |
| `present_sample_t` | `interp_pacing_test` |
| `camera_shift` | `interp_pacing_test` |
| `logic_step_budget` | `interp_pacing_test` |
| `present_granule` | `interp_pacing_test` |
| `skip_extra_course_draw` | `interp_pacing_test` |
| `skip_settled_map_draw` | `interp_pacing_test` |
| `shed_slot_ns` | `interp_pacing_test` |
| `repeat_period_ns` | `interp_pacing_test` |
| `bunched_present_delay_ns` | `interp_pacing_test` |
| `skip_bunched_present` | `interp_pacing_test` |
| `collapse_duplicate_vsync` | `interp_pacing_test` |
| `yield_blocked_draw_lock` | `interp_pacing_test` |
| `absorb_late_wake` | `interp_pacing_test` |
| `pace_present` | `interp_pacing_test` |
| `align_swap` | `interp_pacing_test` |
| `advance_accumulator` | `interp_pacing_test` |
| `word_f` | `interp_joints_test` |
| `f_word` | `interp_joints_test` |
| `stale` | `interp_joints_test` |
| `blend_mtx` | `interp_joints_test` |
| `blend` | `interp_joints_test` |
| `area_camera_layers_ready` | `interp_area_test` |
| `snapshot` | `interp_picture_test` |
| `copied_is` | `interp_picture_test` |
| `cannon_guest_absent` | `cannon_guard_test` |
| `mii_model_draw_ready` | `mii_draw_test` |
| `tile_from_center` | `map_menu_settings_test` |
| `bottom_column` | `map_menu_settings_test` |
| `column_tile` | `map_menu_settings_test` |
| `settings_tile` | `map_menu_settings_test` |
| `overlap` | `map_menu_settings_test` |
| `contains` | `map_menu_settings_test` |
| `window_to_screen` | `map_menu_settings_test` |
| `attachment_view_usage_wanted` | `attachment_view_usage_test` |
| `attachment_view_usage` | `attachment_view_usage_test` |
| `derive_dependency` | `barrier_state_test` |
| `choose_rendering_path` | `rendering_path_test` |
| `format_info` | `cpu_copy_format_test` |
| `subset_candidates` | `wwhd_ports_test` |
| `subset_absent` | `wwhd_ports_test` |
| `covers` | `wwhd_ports_test` |
| `pixels` | `wwhd_ports_test` |
| `outer_pixels` | `wwhd_ports_test` |
| `strip_depth_output` | `wwhd_ports_test` |
| `has_depth_output` | `wwhd_ports_test` |
| `rewrite` | `wwhd_ports_test` |
| `choose_gpu` | `gpu_choice_test` |
| `gpu_restart_pending` | `gpu_choice_test` |
| `gpu_default` | `wwhd_ports_test` |
| `target_bytes` | `wwhd_ports_test` |
| `clear_mask` | `wwhd_ports_test` |
| `plain_params` | `wwhd_ports_test` |
| `pixel` | `bc_reference_test` |
| `channel` | `bc_reference_test` |
| `decode` | `bc_reference_test` |
| `block_bytes` | `bc_reference_test` |
| `checksum` | `shader_disk_cache_test` |
| `put` | `shader_disk_cache_test` |
| `spirv_valid` | `shader_disk_cache_test` |
| `take` | `shader_disk_cache_test` |
| `record_bytes` | `shader_disk_cache_test` |
| `decode` | `shader_disk_cache_test` |
| `encode` | `shader_disk_cache_test` |
| `shader_source_id` | `shader_disk_cache_test` |
| `period_or` | `shader_present_gate_test` |
| `due` | `shader_present_gate_test` |
| `presented` | `shader_present_gate_test` |
| `missed` | `shader_present_gate_test` |
| `allocate` | `buffer_cache_test` |
| `release` | `buffer_cache_test` |
| `reset` | `buffer_cache_test` |
| `key_hash` | `buffer_cache_test` |
| `round` | `buffer_cache_test` |
| `verify` | `buffer_cache_test` |
| `note_write` | `buffer_cache_test` |
| `current` | `buffer_cache_test` |
| `key_eq` | `buffer_cache_test` |
| `idle` | `buffer_cache_test` |
| `resident_target` | `buffer_cache_test` |
| `sweep` | `buffer_cache_test` |
| `classify` | `buffer_cache_test` |
| `bypass_or_miss` | `buffer_cache_test` |
| `memo_slot` | `buffer_cache_test` |
| `over_budget` | `buffer_cache_test` |
| `lru_candidate` | `buffer_cache_test` |
| `under_target` | `buffer_cache_test` |
| `lru_order` | `buffer_cache_test` |
| `limits` | `heat_guard_test` |
| `next_paused` | `heat_guard_test` |
| `parse` | `heat_guard_test` |
| `name` | `heat_guard_test` |
| `to_device` | `heat_guard_test` |
| `to_setting` | `heat_guard_test` |
| `fit_picture` | `tv_stretch_test` |
| `tv_picture` | `tv_stretch_test` |
| `fill` | `aspect_panes_test` |
| `transform` | `aspect_panes_test` |
| `clip` | `aspect_panes_test` |
| `parked_hud` | `aspect_panes_test` |
| `projected_root_name` | `aspect_panes_test` |
| `edge_anchor` | `aspect_panes_test` |
| `mode_from_text` | `aspect_panes_test` |
| `text_from_mode` | `aspect_panes_test` |
| `screen_matrix` | `aspect_ui_test` |
| `widen` | `bg_scroll_wide_test` |
| `should_widen` | `bg_scroll_wide_test` |
| `decide` | `quit_prompt_test` |
| `gameplay_stage` | `quit_prompt_test` |
| `test_answer` | `quit_prompt_test` |
| `suppressed` | `quit_prompt_test` |
| `name` | `game_languages_test` |
| `usable` | `game_languages_test` |
| `choose` | `game_languages_test` |
| `format_game_label` | `window_title_test` |
| `format_base` | `window_title_test` |
| `joining_type` | `rtl_text_test` |
| `presentation_form` | `rtl_text_test` |
| `lam_alef` | `rtl_text_test` |
| `bidi_class` | `rtl_text_test` |
| `visual_order` | `rtl_text_test` |
| `resolve_levels` | `rtl_text_test` |
| `reorder_line` | `rtl_text_test` |
| `shape` | `rtl_text_test` |
| `plan` | `rtl_text_test` |
| `mirror` | `rtl_text_test` |
| `desktop_scale` | `mobile_ui_test` |
| `layout` | `mobile_ui_test` |
| `android_settings` | `mobile_ui_test` |
| `expand_path` | `env_test` |
| `classify` | `background_shaders_test` |
| `parse_level` | `background_shaders_test` |
| `verdict_name` | `background_shaders_test` |
| `level_name` | `background_shaders_test` |
| `level_value` | `background_shaders_test` |
| `must_wait` | `background_shaders_test` |
| `facts` | `background_shaders_test` |
| `left_out_in` | `background_shaders_test` |
| `skipped_in_frame` | `background_shaders_test` |
| `report_line` | `background_shaders_test` |
| `budget_left_ns` | `background_shaders_test` |
| `wait_budget_ms` | `background_shaders_test` |
| `enabled` | `background_shaders_test` |
| `mapping` | `android_controller_test` |
| `combo_edge` | `controller_shortcuts_test` |
| `keyboard_start_select` | `controller_shortcuts_test` |
| `settings_controller_press` | `controller_shortcuts_test` |
| `pressed` | `gamepad_nav_test` |
| `write` | `crash_redact_test` |
| `format` | `perf_metrics_test` |
| `average` | `perf_metrics_test` |
| `level` | `rumble_test` |
| `active` | `rumble_test` |
| `const_pixel_inputs` | `mod_cemu_test` |
| `targets_title` | `mod_cemu_test` |
| `expression` | `mod_cemu_test` |
| `compatible_shader_interface` | `mod_cemu_test` |
| `graph_ms` | `perf_average_test` |
| `line_ms` | `perf_average_test` |
| `compute` | `perf_average_test` |
| `sample` | `perf_average_test` |
| `percentile_ms` | `perf_average_test` |
| `read` | `perf_average_test` |
| `scripted_frames` | `screenshot_test` |
| `key_down` | `screenshot_test` |
| `write_png` | `screenshot_test` |
| `unusable_reason` | `game_folder_test` |
| `poll_controller` | `screenshot_test` |
| `options` | `mod_cemu_test` |
| `texture_extent` | `mod_cemu_test` |
| `shader_source` | `mod_cemu_test` |
| `expand` | `mod_cemu_test` |
| `restore` | `register_blocks_test` |
| `touch` | `register_blocks_test` |
| `include` | `register_blocks_test` |
| `guest_code_valid` | `guest_addr_test` |
| `guest_shift` | `guest_addr_test` |
| `guest_code_range_ok` | `guest_addr_test` |
| `guest_data_valid` | `guest_addr_test` |
| `read_full_state_header` | `full_state_header_test` |
| `restored_pro_controller` | `full_state_header_test` |
| `controller_label` | `full_state_header_test` |
| `parse_bffnt` | `game_font_test` |
| `summary` | `save_preview_test` |
| `play_time` | `save_preview_test` |
| `known_pack` | `mod_content_fs_test` |
| `pack_language` | `mod_content_fs_test` |
| `slug` | `mod_content_fs_test` |
| `is_semver` | `mod_content_fs_test` |
| `parse_definition` | `mod_content_fs_test` |
| `id_ok` | `mod_content_fs_test` |
| `content_manifest_value` | `mod_content_fs_test` |
| `under_ignored` | `mod_content_fs_test` |
| `trim` | `mod_content_fs_test` |
| `unquote` | `mod_content_fs_test` |
| `lower` | `mod_content_fs_test` |
| `json::parse` | `mod_content_fs_test` |
| `inspect_bytes` | `save_preview_test` |
| `driver_version` | `report_header_test` |
| `os_release_pretty_name` | `report_header_test` |
| `windows_name` | `report_header_test` |
| `vulkan_gpu` | `report_header_test` |
| `vulkan_overrides` | `report_header_test` |
| `format` | `report_header_test` |
| `vk_version` | `report_header_test` |
| `shader_irrelevant_reg` | `register_class_test` |
| `changed` | `register_class_test` |
| `build` | `register_class_test` |
| `rebase` | `script_frame_test` |
| `enabled_value` | `script_frame_test` |
| `parse` | `touch_controls_test` |
| `allowed` | `touch_controls_test` |
| `touch_selected` | `touch_controls_test` |
| `visible` | `touch_controls_test` |

## Move the next pure packages

Use the same compare for each package. Keep the C++ result until `NSMBU_ODIN_ONLY=1`. Log `[odin] DIFFER` when `NSMBU_ODIN=1` and the results disagree.

1. `interp_pacing`.
2. Hooks that only read or write guest memory. Run a scripted boot after the check program passes.
3. The Vulkan backend, through the function table in `runtime/src/gfx/renderer.h`. The Metal `.mm` files stay C++.
