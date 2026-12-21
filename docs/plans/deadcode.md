# Dead code candidates

This file tracks code that appears to have no runtime use. Items are candidates for
removal, not authorization to remove them. Check all platform and build paths before
changing code.

## Compiler-confirmed unused functions

The build disables `-Wunused-function` in `CMakeLists.txt:217`. I reran the Linux
runtime C and C++ compile commands from `build/debug/compile_commands.json` with that
warning enabled. These file-local functions were reported unused:

- [ ] `write_rect` in `runtime/src/hooks/map_menu_settings.cpp:197` writes button
  geometry, but has no call sites in the translation unit.
- [ ] `lower_copy` in `runtime/src/mods/packages.cpp:92` lowercases a string, but has
  no call sites in the translation unit.
- [ ] `mark_no_focus` in `runtime/src/gfx/vulkan/overlay_sdl.cpp:134` sets the X11
  `_NET_WM_USER_TIME` property, but has no call sites.
- [ ] `restore_prior_focus` in `runtime/src/gfx/vulkan/overlay_sdl.cpp:148` restores
  X11 focus, but has no call sites. It also appears to be the only consumer of
  `g_prior_focus` and `g_prior_revert`; check whether those variables and any code
  intended to populate them are stale as well.

## Search-only candidates

- [ ] `build_title_version` in `installer/setup.py:175` has no references outside its
  definition in the installer tree.
- [ ] `installed_build` in `installer/setup.py:1766` has no references outside its
  definition in the installer tree.

These are not compiler-confirmed because Python functions can be called by external
imports or reflection. Check supported installer entry points before removal.

## Other confirmed candidate

- [ ] `post_color_fs` in `runtime/src/gfx/post_color.h:129` is compiled into the Metal
  shader library but never bound. The runtime design plan records this at
  `docs/plans/runtime-design.md:279` and `docs/plans/runtime-design.md:296`; a repository
  search found no other reference to the shader entry point. Confirm that no runtime
  shader lookup depends on its name, then remove it if the Metal path still does not
  use it.

## Scan notes

- Recompiled 200 runtime C/C++ translation units using the Linux debug compile
  database with `-Wunused-function` enabled; found the four functions listed above.
  This scan did not cover Objective-C++ files or non-Linux platform configurations.
- Counted Python function/class-name references across tracked Python files, then
  checked the two installer helper candidates with repository search.
- Searched source and project files outside `decomp/` and vendored code for explicit
  unused/dead-code notes, then checked `post_color_fs` references.
- Runtime source files are broadly included by CMake glob patterns, so file presence
  alone was not treated as evidence that a source file is unused.
- This is not a whole-program reachability analysis; dynamic registration, generated
  guest calls, external Python imports, and platform-specific entry points can hide
  references.
