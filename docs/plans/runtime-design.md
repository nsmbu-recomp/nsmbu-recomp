# Runtime design review

This page records a design review of `runtime/` from 17 Dec 2026.
It is not player steps, and it is not the command reference.
Current behavior stays in [developer](../developer/README.md) and [features](../features/README.md).
The OpenGL backend plan is [An OpenGL graphics backend](opengl-backend.md).

The review looks for deepening opportunities.
A deepening puts a lot of behavior behind a small interface.
That interface sits at a seam that tests and callers can both use.
A module is the name for anything with an interface and an implementation.
A deep module gives callers leverage.
A shallow module has an interface nearly as complex as the behavior it exposes.
Locality is the gain when a change, a bug, and a test concentrate in one place.

Scope is `runtime/` only.
Recent churn sits on Vulkan surfaces, shaders, scripting, overlay, and `env.h`.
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

Do not split `draw.cpp`, `backend.cpp`, or `overlay.cpp` by size alone.
Those files are large because the backends and the ImGui page are implementations, not missing interfaces.

## Hot files

Counts below are from the last 80 runtime commits at review time.

| File | Commits |
| --- | ---: |
| `runtime/src/overlay/overlay.cpp` | 16 |
| `runtime/src/main.cpp` | 13 |
| `runtime/src/gfx/vulkan/backend.cpp` | 13 |
| `runtime/src/core/env.h` | 12 |
| `runtime/src/scripting/scripting_ctl.cpp` | 11 |
| `runtime/src/mods/sdk/nsmbu.cpp` | 11 |

## 1. Shared guest-shader rewrite

Strength: Strong.
Dependency: in-process.

Files:

- `runtime/src/gfx/area_sample.h`
- `runtime/src/gfx/banding_dither.h`
- `runtime/src/gfx/vulkan/shaders.cpp`
- `runtime/src/gfx/metal/metal_draw.mm`
- `runtime/src/core/env.h`

### Problem

#69 rewrite and uniform packing leak across Vulkan and Metal.
Vulkan `shaders.cpp` calls `area_sample` and then `banding_dither::wants` and `banding_dither::rewrite`.
Metal `metal_draw.mm` calls `area_sample::rewrite(..., true)` and stops.
`banding_dither::rewrite` returns 0 when `msl` is true.
Soft-cloud LOD, AA tap scale, and probe magenta therefore never reach Metal.
Vulkan writes global `gfxvk::res_scale()` into `fragCoordScale.zw`.
Metal writes `g_target_kx` and `g_target_ky`.
Cloud LOD that reads `.z` therefore sees different values per backend.

### Solution

One host rewrite module takes decompiled source, dialect (`glsl` or `msl`), pack base, and a scale snapshot.
It applies area-sample, cloud LOD, AA scale, and probes.
A second packer fills `fragCoordScale` and related host uniforms from the same scale snapshot.
Each backend only decompiles and binds.

### Before

- Latte decompile in `shaders.cpp`, then GLSL `area_sample`, then GLSL `banding_dither`, then SPIR-V.
- Latte decompile in `metal_draw.mm`, then MSL `area_sample` only.
- Uniform pack: Vulkan `.zw = res_scale`.
  Metal `.zw = target kx / ky`.

### After

- Backend decompile, then `gfx::host_shader::rewrite(src, dialect, pack, scale)`, then compile.
- Backend draw, then `gfx::host_uniforms::pack_frag_coord(scale, aspect)`, then bind.
- A unit test feeds GLSL and MSL samples and checks rewrite output plus packed `.zw`.

### Wins

- Locality: #69 policy sits in one module.
- Leverage: Metal and OpenGL call the same rewrite.
- Tests feed GLSL and MSL without a GPU.
- `area_sample` already shows the shared rewrite pattern.

## 2. Shared render-target surface policy

Strength: Strong.
Dependency: local-substitutable.

Files:

- `runtime/src/gfx/tv_color_depth.h`
- `runtime/src/gfx/vulkan/surfaces.cpp`
- `runtime/src/gfx/metal/metal_surfaces.mm`
- `runtime/src/gfx/vulkan/smoke.cpp`
- `runtime/src/core/env.h` (`NO_RT_MIPS`)

### Problem

`tv_color_depth` is a deep leaf.
The apply path is copied: format mask, render-target gate, pixel-format swap, bytes per block, convert kind, and the log line.
Vulkan `surfaces.cpp` masks with `0x3f` before the gate.
It then falls back to native if the device lacks sampled, transfer, or color-attachment features.
Metal `metal_surfaces.mm` enters the promotion path only when `s->format` is exactly `0x001` or `0x01a`.
Mip-chain eligibility and `NSMBU_NO_RT_MIPS` live in both surface files.
Vulkan defaults off on Mali `vendorID 0x13B5`.
Metal has the same env presence and `=0` rule, and no vendor default.
Commit `7db28898` existed to keep those two copies aligned.
`smoke.cpp` asserts mip-chain layouts through Vulkan internals.

### Solution

A surface-policy module answers promotion and mip eligibility.
It returns the promoted host format and convert for this guest surface, whether this device may keep that format, and whether a mip chain may be built.
Each backend maps the answer onto `VkImage` or `MTLTexture`.

### Before

- `tv_color_depth()` then Vulkan `create_surface_image` apply plus feature fallback.
- `tv_color_depth()` then Metal `make_texture` apply with the exact-format gate.
- `rt_mips_off` and `with_mip_chain` in each surfaces file.
- `smoke.cpp` asserts Vulkan image layouts through backend internals.

### After

- Backend create calls `gfx::surface_policy::promote(desc, scale, device_caps)` and uses the host format.
- Backend sample calls `gfx::surface_policy::want_mip_chain(desc, env, vendor)` and builds or skips.
- Tests cover promote and mip answers.
- Smoke only checks the GPU image the backend built.

### Wins

- Locality: #69 promotion and #137 mip gates stop drifting.
- Leverage: one policy, two adapters.
- The Metal format gate becomes a table test.
- Smoke stops asserting Vulkan internals.

## 3. Guest scene and player view

Strength: Strong.
Dependency: in-process.

Files:

- `runtime/src/hooks/cheats.cpp`
- `runtime/src/hooks/interp.cpp`
- `runtime/src/hooks/cs_probe.cpp`
- `runtime/src/mods/sdk/nsmbu.cpp`
- `runtime/src/save/savestate.cpp`
- `runtime/src/gfx/frame_dump.h`
- `runtime/src/scripting/scripting_ctl.cpp`
- `runtime/src/core/debug_dump.cpp`

### Problem

Course, FieldGame, PlayerMgr, timer, and player-slot offsets are copied across cheats, interpolation, SDK, savestate, and dumps.
`GD(0x101D1604)` and `GD(0x101E6994)` appear in those files.
Scripting `handle_status` and the L-key dump in `debug_dump.cpp` both call `interp::player_snapshot` and `mods::scene::scene_report`.
They then walk the same fields into JSON or text.
`--open` entrance is set from `main.cpp` into `cs_probe.cpp`.

### Solution

One guest-view module owns USA 1.3.0 singletons and player or course reads: `player(i)`, `in_course()`, `timer()`, `scene_report()`.
Cheats write through named fields (`set_lives`, `set_pos`).
SDK, interp, savestate, scripting, and debug dump call that view.
`nsmbu.h` keeps scene actions: goto, leave, and reload.
The view owns reads.

### Before

- `cheats.cpp`, `nsmbu.cpp`, `interp.cpp`, and `cs_probe.cpp` each `ld32(GD(...))`.
- `handle_status` and `debug_dump.cpp` each format the same snapshot.
- `--open` entrance is set from `main.cpp` into `cs_probe.cpp`.

### After

- Callers read `guest_view::player(0)` or `guest_view::scene()`.
- Cheats call `guest_view::set_lives` or `set_player_pos`.
- Status JSON and `debug.txt` format one snapshot.

### Wins

- Locality: a guest layout change touches the view.
- Leverage: scripting, overlay, savestate, and dumps share one snapshot.
- Tests use a guest-memory fixture without the HTTP dispatcher.
- Deletion test: the addresses reappear at six callers.

## 4. Live settings apply

Strength: Strong.
Dependency: in-process.

Files:

- `runtime/src/overlay/overlay.cpp`
- `runtime/src/overlay/hostui.h`
- `runtime/src/scripting/scripting_ctl.cpp`
- `runtime/src/hooks/cheats.h`
- `runtime/src/gfx/vulkan/overlay_sdl.cpp`
- `runtime/src/gfx/metal/menu.mm`
- `runtime/src/gfx/renderer.h`

### Problem

A settings key is persisted in one place and applied in another.
The Cheats tab calls `cheats::set_*` and then `hostui::post(hostui::set)`.
Overlay `frame()` first-run load repeats `hostui::get` plus `cheats::set_*`.
Scripting `apply_script_setting` persists, then live-applies cheat keys only.
Script `resScale` writes `settings.ini` and does not change the live scale.
Overlay internal resolution uses `hostui::res_scale`.
FXAA uses `render::fxaa`.
HDR writes `hdr::` atomics.
Each new live setting adds another copy of get, set, and persist.

### Solution

One `settings::apply(key, value)` validates, persists through `hostui`, and live-applies to cheats, `render::`, or the backend adapter.
Overlay widgets, scripting `setting` and `settings`, and boot load all call that function.
`hostui` stays the persist and window adapter.

### Before

- Overlay tab: `cheats::set_*` plus `hostui::set`.
- Overlay `frame()`: `hostui::get` plus `cheats::set_*`.
- Scripting: `hostui::set` plus cheat keys only.
- Boot: `overlay_sdl` or Metal plist load graphics keys.
- Overlay resolution: `hostui::set_res_scale` then a backend-specific setter.

### After

- Overlay, scripting, and boot load call `settings::apply(key, value)`.
- Apply persists and calls the live setter for cheats, `render::`, or HDR.
- Tests cover cheat keys, `resScale`, and persist-only keys.

### Wins

- Locality: live versus restart-only is declared once per key.
- Leverage: scripts, overlay, and boot share apply.
- A test can call `apply(resScale, 2)` without launching Settings.
- `hostui` stays the persist adapter.

## 5. Before-HUD picture pass on render::Backend

Strength: Worth exploring.
Dependency: ports and adapters.

Files:

- `runtime/src/gfx/renderer.h`
- `runtime/src/gx2/gx2_core.cpp`
- `runtime/src/gfx/vulkan/scene_filter.cpp`
- `runtime/src/gfx/vulkan/present.cpp`
- `runtime/src/gfx/metal/display.mm`
- `runtime/src/gfx/post_color.h`

### Problem

FXAA-before-HUD and sharpen sit on a Vulkan-only call from GX2.
`gx2_core.cpp` `OP_LAYOUT_ROOT` calls `gfxvk::on_layout_root` behind `NSMBU_HAS_VULKAN` and `render::vulkan()`.
Vulkan runs FXAA and `post_color` in `scene_filter.cpp` before the HUD.
Present skips a second FXAA when `tv_scene_smoothed()` is true.
Metal FXAA runs in `display.mm` present, after the HUD.
`post_color_fs` is compiled into the Metal library and never bound.
`scene_filter.cpp` comments that it uses the same FXAA as `present.cpp`.
Metal has a third copy in `display.mm`.

### Solution

Add `on_layout_root` and `scene_already_filtered` to `render::Backend`.
GX2 calls the table.
Each backend implements before-HUD FXAA and `post_color`, or reports that it still filters at present.
Shared FXAA source can follow `post_color.h`.

### Before

- GX2 `OP_LAYOUT_ROOT` runs `if (render::vulkan()) gfxvk::on_layout_root`.
- Vulkan filters in `scene_filter.cpp`.
  Present skips FXAA if the scene is already smoothed.
- Metal runs present `fxaa()` with the HUD.
  `post_color_fs` stays unused.

### After

- GX2 `OP_LAYOUT_ROOT` calls `render::on_layout_root(regs, pane)`.
- The backend table runs Vulkan `scene_filter` or a Metal equivalent.
- Present asks `render::scene_already_filtered()` before a second FXAA.

### Wins

- Locality: picture timing lives with the backend, behind one GX2 hook.
- Leverage: overlay and scripting keep talking to `render::`.
- Metal and Vulkan are already two adapters at this seam.
- The OpenGL plan inherits the same seam.

## 6. Overlay graphics port that hides Vulkan

Strength: Worth exploring.
Dependency: ports and adapters.

Files:

- `runtime/src/overlay/overlay.cpp`
- `runtime/src/overlay/hostui.h`
- `runtime/src/gfx/vulkan/settings.h`
- `runtime/src/gfx/vulkan/device_choice.h`
- `runtime/src/gfx/hdr.h`
- `runtime/src/gfx/metal/menu.mm`

### Problem

Settings talks to `render::` for FXAA and sharpen.
It then includes Vulkan presentation, GPU inventory, Android driver, and HDR atomics.
`overlay.cpp` calls `gfxvk::present_mode_*`, `gfxvk::device_inventory`, `gfxvk::set_device_setting`, and `gfxvk::drivers::*`.
It writes `hdr::enabled`, `hdr::paperWhite`, and other atomics.
`hostui` covers window, DRC, and `res_scale`.
Mac menus in `menu.mm` are a second graphics UI.
`overlay.cpp` changed 16 times in the last 80 runtime commits.

### Solution

Extend the host graphics port with presentation mode, GPU list, and HDR availability and setters.
Overlay draws names and values.
Vulkan and Metal adapters implement or stub those calls.
HDR stays Vulkan-only behind `feature_available`, the same way aniso already is.

### Before

- `overlay.cpp` calls `render::fxaa` and `render::sharpen`.
- `overlay.cpp` calls `hostui::res_scale`.
- `overlay.cpp` calls `gfxvk::present_mode_*`, `gfxvk::device_inventory`, and `hdr::enabled`.
- Metal menus duplicate graphics toggles.

### After

- `overlay.cpp` calls host graphics `present_modes()`, `set_hdr(...)`, and `gpus()`.
- Vulkan and Metal adapters fill those calls.
- `env_test` asserts catalog and placed rows without Vulkan settings headers.

### Wins

- Locality: `overlay.cpp` stops importing `gfxvk` and `hdr::` atomics.
- Leverage: a third backend or the Mac Vulkan menu uses the same port.
- Overlay logic can run against a stub host port.
- Metal and Vulkan already justify the seam.

## Also considered

These ranked below the six candidates.

### Scripting command table

`scripting_ctl.cpp` is a shallow dispatcher over a growing command set.
A table of `{cmd, parse, guest_or_host, reply}` plus a guest-job adapter would stop each new command from touching three switches.
Candidates 3 and 4 remove most of the repeated domain work first.
The dispatcher remains a mechanical tax after those land.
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

## First cut

Tackle candidate 1 first.
#69 still leaks across Vulkan and Metal.
The rewrite is in-process.
`area_sample` already shows the shared pattern.
An OpenGL backend would copy the Vulkan-only path today.
Tests can assert rewrite output and packed `fragCoordScale` without a GPU.
