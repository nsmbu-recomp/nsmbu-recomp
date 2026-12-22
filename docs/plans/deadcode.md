# Dead code candidates

This file tracks code that appears to have no runtime use.
Items are candidates for removal, not authorization to remove them.
Check all platform and build paths before changing code.

## Removed

These unused items were removed after a caller search:

- `write_rect` in `runtime/src/hooks/map_menu_settings.cpp`
- `lower_copy` in `runtime/src/mods/packages.cpp`
- `mark_no_focus`, `restore_prior_focus`, `remember_keyboard_focus`, `g_prior_focus`, and `g_prior_revert` in `runtime/src/gfx/vulkan/overlay_sdl.cpp`
- `build_title_version` and `installed_build` in `installer/setup.py`
- `post_color_fs` and `WWHD_POST_COLOR_MSL` in `runtime/src/gfx/post_color.h`
- `installer/dev_pkg.py`
- `tools/bench/`
- `save_from_launch` in `tools/cli/nsmbu/paths.py`
- unused string and float helpers in `tools/decomp/decomp_index.py`
- unused `cstr_lit` and `split_top` in `tools/verify/autoglue.py`
- `tools/android/test_bake_app_icon.py`
- `tools/issues/` (`sync_recomp.py`, `test_sync_recomp.py`, `cache_issue.py`, and `test_cache_issue.py`)

## Scan notes

- Runtime source files are broadly included by CMake glob patterns, so file presence alone is not evidence that a source file is unused.
- This is not a whole-program reachability analysis.
  Dynamic registration, generated guest calls, external Python imports, and platform-specific entry points can hide references.
