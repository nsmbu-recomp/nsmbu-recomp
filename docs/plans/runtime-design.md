# Runtime design review

This page records a design review of `runtime/` from 22 Dec 2026.
It is not player steps, and it is not the command reference.
Current behavior stays in [developer](../developer/README.md) and [features](../features/README.md).
The OpenGL backend plan is [An OpenGL graphics backend](opengl-backend.md).
The 17 Dec 2026 review named the same six candidates.
This page records which of those deepenings landed, and which remain.

The review looks for deepening opportunities.
A deepening puts a lot of behavior behind a small interface.
That interface sits at a seam that tests and callers can both use.
A module is the name for anything with an interface and an implementation.
A deep module gives callers leverage.
A shallow module has an interface nearly as complex as the behavior it exposes.
Locality is the gain when a change, a bug, and a test concentrate in one place.

Scope is `runtime/` only.
Recent churn still sits on Vulkan surfaces, shaders, scripting, overlay, and `env.h`.
The repo has no `GLOSSARY.md` and no ADRs.
Domain names below are the names the runtime already uses: GX2, render backend, Settings overlay, scripting, cheats, and guest scene.

## Already deep

Keep these seams.
Deleting any of them pushes complexity back into callers.

- `render::Backend` in `runtime/src/gfx/renderer.h` is the GX2 draw table.
- `install_paths` resolves game and save folders at boot.
- `tv_color_depth` decides R8 to R16 and RGBA8 to RGBA16 promotion.
- `area_sample` rewrites GLSL and MSL taps.
- The `env` catalog in `runtime/src/core/env.h` names every `NSMBU_*` row.
- `overlay.h` is the Settings UI seam.
- `gfx::host_shader` rewrites a decompiled guest pixel shader and packs `fragCoordScale`.
- `gfx::surface_policy` answers guest-color8 promotion and render-target mip eligibility.
- `guest_view` owns the FieldGame, PlayerMgr, AreaTask, CourseInfo, CourseTask, and timer reads.
- `settings::apply` persists a settings key and live-applies it.
- `mods::hot_reloading` pack decode owns Yaz0 and SARC entry reads.
- `mods::scene` leave-and-enter owns the course leave, wait, and enter phases.
- `packages::level_files` answers Mods level rows.
- `host_graphics` answers presentation, GPU, HDR, and Android driver reads for Settings.

Do not split `draw.cpp`, `backend.cpp`, or `overlay.cpp` by size alone.
Those files are large because the backends and the ImGui page are implementations, not missing interfaces.

## Landed on 22 Dec 2026

The six candidates from the 17 Dec review, and the three Strong cuts found after that review, are in the tree.
Each one has a unit test that does not start the game.

### 1. Shared guest-shader rewrite

Strength: Strong.
Status: landed.

Files:

- `runtime/src/gfx/host_shader.h`
- `runtime/src/gfx/area_sample.h`
- `runtime/src/gfx/banding_dither.h`
- `runtime/src/gfx/vulkan/shaders.cpp`
- `runtime/src/gfx/metal/metal_draw.mm`
- `runtime/test/host_shader_test.cpp`

Vulkan and Metal both call `gfx::host_shader::rewrite(src, dialect, area_units, pack_base, res_scale)`.
The rewrite applies area-sample taps, then the #69 banding path for that pack.
`banding_dither::rewrite` now accepts MSL as well as GLSL.
Each backend still decompiles and binds.
`pack_frag_coord` fills `.xy` from the host framebuffer factors.
Vulkan still writes `res_scale` into `.zw`.
Metal still writes `g_target_kx` and `g_target_ky` into `.zw`.
The 17 Dec review said cloud LOD reads `.z`.
Current `banding_dither` bakes `nsmbuCloudLodBias` from the `res_scale` argument at rewrite time.
The packing split remains, and the live #69 rewrite no longer consumes `.z`.
`host_shader_test` feeds GLSL and MSL samples and checks rewrite output plus packed `fragCoordScale`.

### 2. Shared render-target surface policy

Strength: Strong.
Status: landed.

Files:

- `runtime/src/gfx/surface_policy.h`
- `runtime/src/gfx/tv_color_depth.h`
- `runtime/src/gfx/vulkan/surfaces.cpp`
- `runtime/src/gfx/metal/metal_surfaces.mm`
- `runtime/test/surface_policy_test.cpp`

`guest_color8` masks the guest format with `0x3f` before the R8 or RGBA8 gate.
Metal used to require the exact values `0x001` or `0x01a`.
Metal now uses the same masked gate as Vulkan, so a format such as `0x41a` can promote.
`promote` still calls `tv_color_depth`.
Each backend still maps the answer onto `VkImage` or `MTLTexture`, and Vulkan still falls back when the device lacks the needed format features.
`rt_mips_off` keeps the `NSMBU_NO_RT_MIPS` rule.
Vulkan still defaults mip chains off on Mali `0x13B5`.
Metal still has no vendor default.
`mip_chain_shape` is the shared eligibility test.
`surface_policy_test` covers the mask, promotion, the Mali default, and the mip shape.

### 3. Guest scene and player view

Strength: Strong.
Status: landed.

Files:

- `runtime/src/hooks/guest_view.h`
- `runtime/src/hooks/interp.cpp`
- `runtime/src/hooks/cheats.cpp`
- `runtime/src/hooks/cs_probe.cpp`
- `runtime/src/mods/sdk/nsmbu.cpp`
- `runtime/src/hle/pad_players.cpp`
- `runtime/src/save/savestate.cpp`
- `runtime/src/gfx/frame_dump.h`
- `runtime/test/guest_view_test.cpp`

`guest_view` owns USA 1.3.0 canons `0x101D1604`, `0x101E6994`, `0x101D1598`, `0x101D18EC`, `0x101D15F0`, and `0x101D15F4`.
`GD()` still remaps those canons for the other supported builds.
Callers read `field_game()`, `player_mgr()`, `player_actor(i)`, `player_snapshot`, `area_task()`, `course_info()`, `course_task()`, `timer()`, and `course_play_active()`.
`interp::player_snapshot` and `interp::set_player_mode` now call that view.
Cheats, the mod SDK, course probe, pad players, savestate, and the frame dump no longer copy those canons.
`nsmbu.h` still owns scene actions such as goto, leave, and reload.
`interp::player_snapshot` still wraps the view, so scripting, dump, replay, and hot reload keep calling interpolation for a player read.
`guest_view_test` maps guest pages and checks slot math, the snapshot, and `set_player_mode`.

## 4. Live settings apply

Strength: Strong.
Dependency: in-process.
Status: landed.

Files:

- `runtime/src/overlay/settings.h`
- `runtime/src/overlay/settings.cpp`
- `runtime/src/overlay/overlay.cpp`
- `runtime/src/overlay/hostui.h`
- `runtime/src/scripting/scripting_ctl.cpp`
- `runtime/src/hooks/cheats.h`
- `runtime/src/gfx/vulkan/overlay_sdl.cpp`
- `runtime/src/gfx/metal/menu.mm`
- `runtime/src/gfx/renderer.h`
- `runtime/test/settings_apply_test.cpp`

### Problem

A settings key is persisted in one place and applied in another.
The Cheats tab calls `cheats::set_*` and then `hostui::post(hostui::set)`.
Overlay `frame()` first-run load repeats `hostui::get` plus `cheats::set_*`.
Scripting `apply_script_setting` persists, then live-applies cheat keys only.
Script `resScale` writes `settings.ini` and does not change the live scale.
Overlay internal resolution uses `hostui::res_scale`.
FXAA uses `render::fxaa`.
HDR writes `hdr::` atomics.
Invincible added another Cheats-tab pair of `cheats::set_invincibility` and `hostui::set("invincibility")`.
Each new live setting adds another copy of get, set, and persist.

### Solution

One `settings::apply(key, value)` validates, persists through `hostui`, and live-applies to cheats, `render::`, or the backend adapter.
Overlay widgets, scripting `setting` and `settings`, and boot load all call that function.
`hostui` stays the persist and window adapter.

### Landed

- Overlay, scripting, and boot load call `settings::apply(key, value)`.
- Apply persists unless the key is env-locked, then calls the live setter for cheats, `render::`, or HDR.
- Script `resScale` now changes the live scale through `hostui::set_res_scale`.
- `settings_apply_test` calls `apply("resScale", "2")` and checks live scale plus persist.

### Wins

- Locality: live versus restart-only is declared once per key.
- Leverage: scripts, overlay, and boot share apply.
- A test can call `apply(resScale, 2)` without launching Settings.
- `hostui` stays the persist adapter.

## 5. Before-HUD picture pass on render::Backend

Strength: Worth exploring.
Dependency: ports and adapters.
Status: landed for the backend seam.
Metal still filters at present.

Files:

- `runtime/src/gfx/renderer.h`
- `runtime/src/gx2/gx2_core.cpp`
- `runtime/src/gfx/vulkan/backend_table.cpp`
- `runtime/src/gfx/vulkan/present.cpp`
- `runtime/src/gfx/metal/metal_backend.mm`
- `runtime/test/backend_picture_test.cpp`

### Problem

FXAA-before-HUD and sharpen sit on a Vulkan-only call from GX2.
`gx2_core.cpp` `OP_LAYOUT_ROOT` calls `gfxvk::on_layout_root` behind `NSMBU_HAS_VULKAN` and `render::vulkan()`.
Vulkan runs FXAA and `post_color` in `scene_filter.cpp` before the HUD.
Present skips a second FXAA when `tv_scene_smoothed()` is true.
Metal FXAA runs in `display.mm` present, after the HUD.
`post_color_fs` is compiled into the Metal library and never bound.
`display.mm` never calls `render::sharpen()` or `render::vibrance()`.
Metal menus still save those prefs, and Settings still says the pass is before the HUD.
`scene_filter.cpp` comments that it uses the same FXAA as `present.cpp`.
Metal has a third copy in `display.mm`.

### Solution

Add `on_layout_root` and `scene_already_filtered` to `render::Backend`.
GX2 calls the table.
Each backend implements before-HUD FXAA and `post_color`, or reports that it still filters at present.
Shared FXAA source can follow `post_color.h`.

### Landed

- GX2 `OP_LAYOUT_ROOT` calls `render::on_layout_root(regs, pane)`.
- Vulkan wires `gfxvk::on_layout_root` and `gfxvk::tv_scene_smoothed`.
- Present asks `render::scene_already_filtered()` before a second FXAA.
- Metal leaves `on_layout_root` empty and reports `scene_already_filtered` false, so Metal still filters at present.
- `backend_picture_test` installs a fake backend and checks the two table calls.

### Wins

- Locality: picture timing lives with the backend, behind one GX2 hook.
- Leverage: overlay and scripting keep talking to `render::`.
- Metal and Vulkan are already two adapters at this seam.
- The OpenGL plan inherits the same seam.

## 6. Overlay graphics port that hides Vulkan

Strength: Worth exploring.
Dependency: ports and adapters.
Status: landed.

Files:

- `runtime/src/gfx/host_graphics.h`
- `runtime/src/gfx/host_graphics.cpp`
- `runtime/src/overlay/overlay.cpp`
- `runtime/src/overlay/hostui.h`
- `runtime/src/gfx/vulkan/settings.h`
- `runtime/src/gfx/vulkan/device_choice.h`
- `runtime/src/gfx/hdr.h`
- `runtime/test/host_graphics_test.cpp`
- `runtime/test/env_test.cpp`

### Problem

Settings talks to `render::` for FXAA and sharpen.
It then includes Vulkan presentation, GPU inventory, Android driver, and HDR atomics.
`overlay.cpp` calls `gfxvk::present_mode_*`, `gfxvk::device_inventory`, `gfxvk::set_device_setting`, and `gfxvk::drivers::*`.
It writes `hdr::enabled`, `hdr::paperWhite`, and other atomics.
`hostui` covers window, DRC, and `res_scale`.
Mac menus in `menu.mm` are a second graphics UI.

### Solution

Extend the host graphics port with presentation mode, GPU list, and HDR availability and setters.
Overlay draws names and values.
Vulkan and Metal adapters implement or stub those calls.
HDR stays Vulkan-only behind `feature_available`, the same way aniso already is.

### Landed

- `overlay.cpp` calls `host_graphics` for present modes, GPU rows, HDR snapshot, and Android drivers.
- HDR writes still go through `settings::apply`.
- Vulkan fills those calls.
- A build without Vulkan stubs present modes, GPUs, and drivers.
- `host_graphics_test` compiles the stub port.
- `env_test` asserts present-mode constants from `host_graphics.h`.
- Mac menus in `menu.mm` still talk to `gfxvk` for present-mode persist.

### Wins

- Locality: `overlay.cpp` stops importing `gfxvk` and `hdr::` atomics.
- Leverage: a third backend or the Mac Vulkan menu uses the same port.
- Overlay logic can run against a stub host port.
- Metal and Vulkan already justify the seam.

## Found after 17 Dec 2026

Hot reload, Mods, and pad players landed after the first review.
These cuts ranked Strong in the 22 Dec pass.

### Pack bytes behind a pack module

Strength: Strong.
Dependency: in-process.
Status: landed.

Files:

- `runtime/src/mods/hot_reloading/pack.h`
- `runtime/src/mods/hot_reloading/pack.cpp`
- `runtime/src/mods/hot_reloading/pack_live.cpp`
- `runtime/src/mods/hot_reloading/archives.cpp`
- `runtime/src/overlay/game_font.cpp`
- `runtime/test/pack_test.cpp`

`pack` loads bytes, decodes Yaz0, and returns SARC entries.
`archives.cpp` asks for entries and bytes.
`game_font.cpp` uses the same Yaz0 and `sarc_find`.
SARC field helpers stay private in `pack.cpp`.
`live_pack_path` lives in `pack_live.cpp` so the host test does not need guest stubs.
`pack_test` feeds a tiny Yaz0 and SARC fixture.

### One leave-and-enter sequencer

Strength: Strong.
Dependency: in-process.
Status: landed.

Files:

- `runtime/src/mods/sdk/leave_enter.h`
- `runtime/src/mods/sdk/leave_enter.cpp`
- `runtime/src/mods/sdk/leave_enter_game.cpp`
- `runtime/src/mods/hot_reloading/service.cpp`
- `runtime/src/scripting/scripting_ctl.cpp`
- `tools/cli/nsmbu/commands.py`
- `runtime/test/leave_enter_test.cpp`

One guest-scene sequencer owns Idle, Leave, WaitLeft, Enter, and WaitCourse.
Mods Open, Mods hard Reload, and scripting `reload_pack` request that sequencer.
Python `reload_pack` sends one command and waits for the course.
`leave_enter_test` drives the phases against a fake host.

### Mods view answers level rows

Strength: Strong.
Dependency: in-process.
Status: landed.

Files:

- `runtime/src/mods/packages.h`
- `runtime/src/mods/packages.cpp`
- `runtime/src/overlay/overlay.cpp`
- `runtime/test/mod_package_test.cpp`

`level_files()` returns pack token, label, host path, and watch flag.
Overlay draws Open, Edit, and Reload from that query.
`mod_package_test` asserts one `1-1` row and the watch flag after `set_level_watch`.

## Also considered

These ranked below the remaining candidates.

### Scripting command table

`scripting_ctl.cpp` is a shallow dispatcher over a growing command set.
A table of `{cmd, parse, guest_or_host, reply}` plus a guest-job adapter would stop each new command from touching three switches.
Candidate 4 removes most of the repeated settings work first.
The dispatcher remains a mechanical tax after that lands.
Strength: Speculative.
Dependency: in-process.

### Boot sequencer

`install_paths` is already deep.
`main.cpp` still owns crash handling, argv, `--renderer-smoke`, `--open`, and renderer choice.
`--open` parses pack, area, entrance, and save.
It then calls `mods::packages::set_open_pack` and `nsmbu_set_story_entrance`.
A `boot::parse` and `boot::start` would help after `--open` entrance lives on the guest view.
Strength: Speculative.
Dependency: in-process.

### Env snapshot

The catalog is a real module.
`Var` still calls `getenv` on every read, and many sites freeze `static const bool`.
A process snapshot with explicit live versus restart keys pairs with candidate 4.
Strength: Speculative.
Dependency: in-process.

## Next cut

The Strong and Worth exploring cuts from this review have landed.
The next remaining items are speculative: a scripting command table, a boot sequencer, and an env snapshot.
Metal still filters FXAA at present, and Mac menus still persist present mode through `gfxvk`.
