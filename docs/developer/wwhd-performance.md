# Performance work from the Wind Waker port

This list is the renderer and frame-pacing work in `vendor/ZeldaWWHDRecomp` that this port does not have yet.
The submodule is commit `264f53ee` (2026-10-29, tag v0.5.0).
Read that tree again when the submodule moves.
Measurements below are from `vendor/ZeldaWWHDRecomp/docs/performance.md` and `vendor/ZeldaWWHDRecomp/docs/vulkan.md`.
They are Wind Waker scenes on the machines named there.
Repeat them on 1-1 and the world map before you keep a change.
Profile with the steps in [performance.md](performance.md).

Copy the decision and the tests.
Leave Wind Waker game hooks in that tree.
Those hooks include the sun depth peek, true 60 fps, and effect blends.

## Already in this port

Do not port these again.
The names here are the NSMBU flags.

- Lazy `GX2DrawDone` and asynchronous present are `NSMBU_VK_LAZY_DRAW_DONE` and `NSMBU_VK_ASYNC_PRESENT`.
- The fifteen Vulkan CPU paths in [vulkan.md](vulkan.md) are on by default.
- Draw batching defaults to 2,048 draws.
- Page write tracking, xxHash, and the partial thin1 upload are in [performance.md](performance.md).
- `GX2Invalidate` already matches a sorted range list.
- Guest functions with calls already reload only live registers.
- The upload arena can read host-cached slices (`NSMBU_VK_UPLOAD_READS`).
- The submission ring is four slots, in `runtime/src/gfx/vulkan/backend.h`.
  The Wind Waker port measured eight slots and kept four.
  Eight slots added memory and did not raise the frame rate.

## Pull these

Take them in this order.
Each item names the Wind Waker source and the check that must pass here.

### 1. Narrow Metal shader keys

`runtime/src/gfx/metal/metal_draw.mm` in this port still builds `stage_state_hash` from a wide register gather.
That gather includes all 18 texture units, the color-target words, and the sampler words.
The Vulkan renderer here already uses a two-level key.
See [vulkan.md](vulkan.md).

The Wind Waker Metal renderer stores the wide key as the recipe name and translates with the narrow key.
`WWHD_MTL_SHADER_KEY_VERIFY=1` translates a wide key again and compares the MSL.
`WWHD_MTL_WIDE_SHADER_KEYS=1` restores the wide key for a comparison.
On one Outset route with empty caches, translations fell from 5,782 to 572.
`shaders.bin` fell from 6.8 MB to 0.69 MB.
An old 82 MB cache still resolved.

This is the open boot-time lead in [performance.md](performance.md).
`cache_load` decompiles every cached shader before the first draw.

The narrow key, `NSMBU_MTL_SHADER_KEY_VERIFY`, and `NSMBU_MTL_WIDE_SHADER_KEYS` are in
`runtime/src/gfx/metal/metal_draw.mm`.
The `[gfx shader key]` line is the report. The numbers are in [performance.md](performance.md).
Dumped frames of 1-1 and the world map must match the wide-key build.
A warm cache from a previous build must still load.
This item stays here until that report passes. The Linux session that added the key could not build Metal.

### 2. Flip a late frame when it is ready

`vendor/ZeldaWWHDRecomp/runtime/src/gx2/vsync_pacing.h` (`flip_executed`) is the rule.
A frame that is ready after its vsync tick flips then.
Lateness under one 59.94 Hz vsync keeps the grid.
More lateness moves the grid to that flip.
Frames that are on time still flip on the grid.

`GX2WaitForVsync` in `runtime/src/gx2/gx2_core.cpp` still sleeps until the next tick.
`absorb_late_wake` drops whole missed periods.
It does not flip a frame that missed its tick by a short time.
`NSMBU_VK_READY_FLIP_WAIT=1` and `NSMBU_VK_READY_FLIP_PARK=1` are opt-in and default off.

On an M3 Max with 15 ms of extra render work, 60 fps output rose from about 30 flips/s to about 56.
Logic steps rose from about 15/s to about 28/s.
The same machine with no extra load stayed at 59.9 flips/s.

Make the late flip the default.
Keep the opt-in flags so a run can restore the old wait.
Compare a capped 1-1 replay and `nsmbu bench overworld` with validation off.
Three runs per side.
Use the median.
`runtime/test/interp_pacing_test.cpp` should cover a frame that is 1 ms late and a frame that is one vsync late.

### 3. Keep game speed when the render thread is short of a frame

The Wind Waker schedule is the vsync grid, not a private 30.000 Hz clock.
The sources are `vsync_pacing.h` (`step_due`, `slot_tick`) and `runtime/src/interp_pacing.h` (`slot_step_start`, `logic_pass_elapsed`, `wait_after_drop`, `keep_window`, `skip_to`).
Issues in that port: #125, #164, #178, and #254.

This port already has an accumulator, hold shedding, and `pace_present` in `runtime/src/hooks/interp_pacing.h`.
Hold shedding pauses every in-between frame when a logic pass is slow.
The Wind Waker rule skips only the in-between frames the deficit needs.
A skip starts the next logic pass at once.
A step up to two steps late keeps the schedule.
A machine at about 45 fps then held about 30 logic steps/s instead of about 23.

Port those four functions and their tests.
Leave the course camera, the tile matrix, and the grass vertex patch in `runtime/src/hooks/interp.cpp`.
At 60 fps with a full budget, the picture rate must stay on the vsync.
With a render thread that cannot hold 60, logic must stay near 60 steps/s.

### 4. Hold an early present so 60 fps frames stay even

`EvenSchedule` in the Wind Waker `interp_pacing.h` holds a frame that is ready early.
The hold is one interval after the previous present, minus 1/128 of that interval.
A late frame goes out at once.
No frame waits longer than one interval.
The game does not wait on the hold.

`pace_host_present` in `gx2_core.cpp` returns when the period is above 10 ms.
A 60 fps period is 16.7 ms, so that path does not run at 60 fps.
That is the case the Wind Waker change fixed.
On a Xiaomi 14, frames shown for two refreshes rose from about 67–76% to about 92–96%.
On a Mac with an uneven test load, two-refresh frames rose from 49% to 88–97%.

Wind Waker enables this on Android and leaves it off elsewhere.
`WWHD_INTERP_EVEN_PACING=0` or `1` overrides that.
Match that default.
Check the present intervals on a 120 Hz display at the 60 fps cap.

### 5. Shader compile Fast

`vendor/ZeldaWWHDRecomp/runtime/src/background_shaders.h` is the setting.
Off waits so the frame is complete.
Fast waits at most 4 ms in the frame, then omits the draw until the compile finishes.
Readback targets, copied targets, and one-off targets still wait.
The default stays Off.

On a Mac with empty caches, shader waits fell from 2.1–3.6 s per first visit to 0.4–0.5 s.
Fast omitted about 810 draws across 38 frames.
Warm caches omitted none.

The sun-depth exception stays in the Wind Waker tree.
List the NSMBU targets the CPU reads back.
Keep those targets on the exact wait.
`build/debug/nsmbu --renderer-smoke` must pass.
A first visit with an empty cache must show the omitted draws in the log.

### 6. Dynamic resolution

`vendor/ZeldaWWHDRecomp/runtime/src/dynres.h` lowers the internal scale while the GPU misses the frame rate.
The floor is 75% or 50% of the chosen scale.
The default is off.
Neighbor scales stay allocated, about 35–55 MB at 1x.
A scale change copies.
It does not rebuild every image on the hitch frame.

Add it only for a GPU-bound scene.
A CPU-bound 1x replay must stay at the chosen scale.
The performance report should name the factor in effect.

### 7. Record Vulkan on a second thread

`vendor/ZeldaWWHDRecomp/runtime/src/gfx/vulkan/record_worker.h` moves `vkCmd*` calls off the render thread.
The render thread still chooses shaders, textures, and uploads.
The Wind Waker docs once said the default was on for Android.
The header now returns false from `record_worker_default()`.
On a Xiaomi 14 the typical frame was about 0.6 ms faster.
The slowest 1% of frames were about 3 ms slower.
1% low fps at a 120 fps cap fell from 49 to 42.

Port the worker only after a phone profile shows the render thread inside Vulkan recording.
Leave the default off.
`NSMBU_VK_RECORD_WORKER=1` is the override to measure.

### 8. Texture budget

`vendor/ZeldaWWHDRecomp/runtime/src/gfx/vulkan/texture_budget.h` releases images the GPU has not sampled recently.
The goal is GPU memory on a phone.
It is not a frame-time cut.
Port it when a device runs out of image memory.
A desktop 1-1 run should not release a texture the next frame samples.

## Leave these

- The sun depth peek in `peekz.cpp`.
  NSMBU has no matching read.
- CPU vertex conversion in `vertex_cpu_decode.h`.
  That path is a driver diagnostic (`WWHD_VK_CPU_VERTICES`).
  It moves attribute decode onto the CPU.
- A 40 fps mode as a replacement for the current ladder.
  This port offers 30, 60, 120, 144, 165, 240, and a custom cap from 60 to 1000.
  Add 40 fps later if a 40 Hz or 80 Hz panel needs even refresh counts.
  Keep the rates this port already has.
- The surface interval index.
  The Wind Waker notes measured invalidation under 0.30 ms per frame and skipped the index.
  This port already uses a sorted range list.
- A submission pool of eight.
  The measurement kept four.
- True 60 fps, cloth, and effect interpolation.
  Those hooks are Wind Waker actors.
- Depth clamp on panvk.
  That change is a picture fix for Mali, not a speed change.
- The Windows ARM thread sampler.
  Pull `thread_sampler.cpp` when an ARM Windows machine is the profile target.

## Check a port

Use one Release binary, a warm shader cache, and validation off.
Run three times per side and keep the median.
`[prof]` frame time can swing about 20% between single runs on the machine in [performance.md](performance.md).

1. `nsmbu test replay-1-1` must report `player state matched`.
2. Uncapped `nsmbu replay 1-1` at 1x and at 2x, with immediate present.
3. `nsmbu bench overworld` for the world-map windows.
4. `build/debug/nsmbu --renderer-smoke` after the renderer edit.
5. For a pacing change, also run `runtime/test/interp_pacing_test.cpp`.
