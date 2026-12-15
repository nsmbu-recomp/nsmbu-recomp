# Port Wind Waker v0.6 renderer changes

Reviewed `vendor/ZeldaWWHDRecomp` from `ee0e94d7` (tag v0.5.3) through `0ba6a4bc` (tag v0.6.2, 2026-12-10).
The submodule is at that tag.
The v0.5.2 ports in [performance.md](../developer/performance.md) stay as they are.
Do the work in the order below.
Keep a change only when its check at the end of this file passes.

Numbers from Wind Waker are that game's scenes, on the machines named in `vendor/ZeldaWWHDRecomp/docs/performance.md`.

## Move log writes off the frame thread

Wind Waker commit `a0ed98db` stops a stutter every 300 frames.
The decomp build wrote about twenty statistics lines on the render thread.
Those lines took the log lock and wrote the console.
On Windows that console write is slow.
Frames reached 136 ms.
The lines now stay off unless the detailed performance log is on.
`log_msg` queues the line.
One writer thread writes the file and the console.
`WWHD_LOG_SYNC=1` writes on the caller.
The queue is `vendor/ZeldaWWHDRecomp/runtime/src/log_queue.h`.
The test is `runtime/tools/log_queue_test.cpp`.

Ported.
`log_msg` formats the line, stores it in the 200-line crash ring, and queues it.
One writer thread writes stderr, logcat, and the log sink in order.
`NSMBU_LOG_SYNC=1` keeps the write on the caller.
`log_flush` runs before exit and from `fatal`.
A crash handler copies queued lines with `try_take` and no wait, then the ring.
`runtime/test/log_queue_test.cpp` checks order, a slow writer, flush, and a crash take.
That test passed.

1. Format the line, store it in the crash ring, and queue it.
2. A writer thread writes stderr and the log sink in order.
3. `NSMBU_LOG_SYNC=1` keeps the current write on the caller.
4. Flush the queue before exit and from `fatal`.
5. A crash handler copies queued lines with no wait.
6. The crash log still receives the ring.

The step is done when all of these hold:

- A unit test checks order, a slow writer, flush, and a crash take.
- `NSMBU_PROFILE=1` on 1-1 still prints `[prof]`.
- The render thread does not call `vfprintf`.
- A crash log still contains the last lines.

## Confirm the font ramp before sharper text

Wind Waker commit `ccdeb5fe` (#621) draws layout text crisp above 1x.
Two pixel shaders, each 528 bytes, sample one BC4 font sheet.
Their program hashes are `0xb84517cef37ac92d` and `0xd9953dbd73143099`.
The sheet stores two coverage ramps in one alpha value.
Below 0.54 the value is the border.
At 0.54 and above the value is the fill.
The shader steepens each ramp by the screen gradient.
The gain is the resolution scale.
At scale 1 the sample stays as it was.
Icons stay as they were.
The option defaults on (`WWHD_SHARP_TEXT`).
The source is `vendor/ZeldaWWHDRecomp/runtime/src/gfx/sharp_text.h`.

Those hashes are Wind Waker programs.
Leave them in that tree.
NSMBU text comes from the layout library (`references/Lyt` in [names.md](../developer/names.md)).

1. Find the pixel shaders that sample HUD glyphs and menu glyphs.
2. Use 1-1 and the world map.
3. Read the alpha test in the decompiled GLSL.
4. Continue only when that test matches the two-ramp rule above.
5. Add one uniform, `uf_texNSharp`, as `sharp_text.h` describes.
6. Set the gain only for a coverage sheet.
7. A coverage sheet has one or two channels.
8. Its component select is constant 1 for RGB and one channel for alpha.
9. Leave every other texture at gain 0.

The step is done when a 2x dump of 1-1 shows crisp counters.
The 1x dump matches the build from before the change.
`build/debug/nsmbu --renderer-smoke` passes.

Stopped.
The USA 1.3.0 font shaders are the three 528-byte pixel programs in `content/CAFE/font_BuildinShader.gsh`.
Their program hashes are `0xd9f064ae2001b85f`, `0x0f817a1828ed0c25`, and `0x9bc55a95da908f7a`.
None of the 18,814 pixel shaders in that dump contains the constant 0.54.
The glyph programs compare the texture sample with the hardware constant 0.5 (`SETGT_DX10 0.5, sample`) and add 0.5 to that sample.
That is not the two-ramp split.
The uniform was not added.

## Smooth the scene before the HUD

Wind Waker commit `6d5a263f` (#587) runs FXAA on the TV scene.
The point is the first layout root in that picture.
HUD, text, and menus draw after the point, so they stay sharp.
`WWHD_FXAA_HUD=1` restores a smooth of the whole picture.
The GLSL is `vendor/ZeldaWWHDRecomp/runtime/src/gfx/vulkan/fxaa_glsl.h`.
The marker is `vendor/ZeldaWWHDRecomp/runtime/src/hud_layout.h`.
It selects the first layout root on the 16:9 TV picture.

NSMBU runs that same FXAA in the window composite (`runtime/src/gfx/vulkan/present.cpp`).
The HUD is already in the picture.
FXAA then softens the HUD.

Leave Wind Waker `hook_02877100` in that tree.

1. Find the first layout-root draw into the 1280x720 TV target.
2. The course HUD entry `f_0252F900` is game logic.
3. Use a live frame to name the draw.
4. Mark the target while FXAA is on.
5. Run FXAA on the color image at that mark.
6. Draw the HUD after the mark.
7. `NSMBU_FXAA_HUD=1` keeps today's full-picture smooth.
8. With FXAA off, emit no mark.

The step is done when FXAA on, at 1x and at 2x, leaves HUD text sharp.
3D edges stay smoothed.
A dump with FXAA off matches the build from before the change.
`--renderer-smoke` passes.

Ported on the Vulkan path.
`OP_LAYOUT_ROOT` in `runtime/src/gx2/gx2_core.cpp` calls `gfxvk::on_layout_root`.
The first colour target whose guest size matches `hud_layout::tv_picture` is the mark.
FXAA copies that image aside and draws the present FXAA function back into it.
HUD draws after that mark stay unsmoothed.
`NSMBU_FXAA_HUD=1` emits no mark and the window composite still smooths the whole picture.
With FXAA off, the mark is not emitted.
A frame that was already smoothed is not smoothed again at present time.
The Metal present path is unchanged.
A Mac run is still required before that picture counts as checked.
The first TV root on a live 1-1 frame is pane `4C606D24`, colour `F5C7B800`, guest 1280x720.
16:9 used to skip that root, because aspect correction is off.
`hook_02ABCAE8` now emits the root on 16:9 as well.
A 1x dump and a 2x dump with FXAA on keep the white pixels of the score and the world-map labels.
The tree edges in those dumps are smoother than the same frames with FXAA off.
The world-map dump with FXAA off matches the picture from before this change.
The 1-1 dump with FXAA off does not.
After the same state load, the player sits a few pixels lower than in the previous build.
`--renderer-smoke` passed.

## Add CAS and vivid colour after that mark

Wind Waker commit `4ee5d5c8` (#746) adds two scene controls.
Both run on the finished scene, after FXAA and before the HUD.
Sharpening is AMD contrast-adaptive sharpening (CAS).
Strength 0 to 1 scales the lobe up to -1/5.
The result stays inside the 3x3 neighbourhood.
Colour 1 is the original picture.
Colour 0 is grey.
Colour 2 doubles saturation and stops before a channel clips.
The **Vivid** button is 130%.
Both controls default off.
The shader text is `WWHD_POST_COLOR_CORE` in `vendor/ZeldaWWHDRecomp/runtime/src/gfx/post_color.h`.
One string serves GLSL and MSL.

Start this step only after the HUD mark from the previous step exists.

1. Run the pass on the scene image in SDR, before any HDR map.
2. Default both controls off.
3. Save them with the other graphics settings.
4. `NSMBU_SHARPEN` and `NSMBU_VIBRANCE` override the save at start.

The pass samples the full scene once.
It changes the picture.
Time a scene with both controls off.
On a GPU-bound scene, leave both off for the measurement runs in [performance.md](../developer/performance.md).

The step is done when strength 0 and saturation 100% match the picture from the FXAA step.
A unit test matches `post_color::sharpen` and `post_color::vibrance`.
`--renderer-smoke` passes.

Put the same shader text in the Metal present path (`runtime/src/gfx/metal/display.mm`).
Linux builds omit Metal sources.
A Mac run is still required before you treat the Metal picture as checked.

Ported.
The pass is `runtime/src/gfx/vulkan/scene_filter.cpp`, on the same TV mark, after FXAA and before the HUD.
Strength 0 and saturation 100% skip the pass.
Both controls default off.
**Settings → Graphics** saves Sharpening and Colour next to edge smoothing.
**Vivid** sets colour to 130%.
`NSMBU_SHARPEN` and `NSMBU_VIBRANCE` override the save at start.
`runtime/test/post_color_test.cpp` matches `post_color::sharpen` and `post_color::vibrance`.
That test passed.
The Metal present shader in `runtime/src/gfx/metal/display.mm` contains the same core.
This Linux build does not compile that file.
Leave both controls off for the measurement runs in [performance.md](../developer/performance.md).
The picture dumps kept both controls at the default, so this pass did not run.
This machine did not run the Release timing set.

## Android core choice, after a phone profile

Wind Waker #810 adds **Settings → Graphics → Keep off the fastest cores**.
The control defaults off.
The game thread, the render thread, and the record thread move to the next cores.
Other threads avoid the fastest cores.
Wind Waker has not measured the battery effect.
A device whose other cores are too slow shows fewer frames.
The rules are `vendor/ZeldaWWHDRecomp/runtime/src/platform/core_choice.h`.
The move is `core_mover.h`.

NSMBU already has the heat guard ([frame-rate.md](../features/frame-rate.md)).

Port this only after a phone profile.

1. The profile shows the frame threads on the fastest cores.
2. The next cores still hold 60 fps.
3. Keep the setting off by default.
4. `NSMBU_AVOID_FASTEST_CORES` overrides it.
5. Port the pure rules in `core_choice.h` and their test.
6. Skip a core when its capacity cannot be read.

The step is done when `core_choice_test` passes on this machine.
One phone run logs the core masks.
If that phone drops below 60 fps, leave the setting off and record the run here.

Stopped.
No phone is attached, and this machine has no phone profile of the frame threads.
The setting was not added.

## Dynamic resolution stays gated

`dynres.h` stays the gated item in [performance.md](../developer/performance.md).
Wind Waker commit `58568893` (#728) belongs in any later port of that file.
Kept images of neighbour scales take texture views only.
A full view copy crashed the NVIDIA driver (`nvoglv64.dll`).
The copy included cloud-shadow depth views.

Port `dynres.h` only after a profile shows the GPU missing the frame cap.
Issue #109 (about 40 fps, RTX 3070, internal resolution 2x) is one candidate scene.
Include the #728 view rule in that same change.
A 1x replay that is CPU-bound stays at the chosen scale.

## These stay in the Wind Waker tree

- Toon clouds (`01ef84ee`, `runtime/src/gfx/vulkan/clouds.cpp`, `runtime/src/gfx/metal_clouds.mm`).
  The host shader evaluates each puff once per pixel and skips empty rays.
  NSMBU has no `clouds.cpp`.
  Course clouds are guest shaders.
  Issue #69 is 8-bit banding on the 720p target, and that fix is already on main.
- The light buffer in `area_sample.h`, `draw.cpp`, and `surfaces.cpp` (console-grid taps, shadow blur, hybrid shadows).
  NSMBU has no host light buffer.
- Faster-rendering holds (`8ce72c2c` #721, `49fd4b97` #720, cheapib B1).
  The decomp build replays unchanged draws and holds one submission slot.
  NSMBU has no hold slot.
  The ring stays at four slots.
  An eight-slot ring was already measured and rejected.
- True 60, 90, and 120 logic.
  Those hooks are Wind Waker actors.
  A present cap of 90 already fits the custom cap, 60 to 1000, in `runtime/src/hooks/interp_pacing.h`.
- The decomp performance report (`d9d08d77`).
  NSMBU `[prof]` already names the draw phases.
- The CPU `GX2CopySurface` depth bit (`2c1f16ea`).
  NSMBU `cpu_copy_format` always passes depth as false.
  The float-colour crash in that commit does not apply here.
  A depth surface still uses the colour tile order.
  Treat that as a separate picture bug.

## Check each kept change

Use one Release binary, a warm shader cache, and validation off.
Run three times per side.
Keep the median.
`[prof]` frame time on this machine can swing about 20% between single runs.

1. `nsmbu test replay-1-1` reports `player state matched`.
2. Run uncapped `nsmbu replay 1-1` at 1x and at 2x, with immediate present.
3. Run `nsmbu bench overworld` for the world-map windows.
4. Run `build/debug/nsmbu --renderer-smoke` after a renderer edit.

A picture change also needs dumps of 1-1 and the world map.
Use the same frames for both sides.
Dump once with FXAA on and once with FXAA off.

Linux on this machine can check Vulkan only.
Metal picture checks wait for a Mac.
