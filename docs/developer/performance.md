# Performance notes

Measurements from this port.

[How to profile](#how-to-profile) is the procedure.
Each later heading is one measurement.
The title names the date of that run.

## How to profile

A full course measurement is `nsmbu test replay-1-1`.
That case plays the 1-1 pad timeline (`tools/scripting/replays/course_1_1.py`) on the debug build in fast forward, with immediate present and resolution scale 1.
Pass `--show` to leave the window on screen.
It passes when the log contains `player state matched`.
`[prof]` in that log is the course trace.

See [Partial upload of the 1-1 CPU texture](#partial-upload-of-the-1-1-cpu-texture-2026-10-17) for the 2026-10-17 Release numbers.

Load slot 1 to reach 1-1.
Do this before you play through the title screen.
Slot 1 is `nsmbu/states/slot1.bin` when you use `nsmbu run` / `nsmbu launch`.
Otherwise it is under the platform config folder (`~/.config/nsmbu/states/` on Linux).
`NSMBU_STATE_LOAD_AT` is `TV frame:slot`.
Frame 700 is after the boot threads exist.
The log line `Loaded slot 1` means the load worked.

```sh
nsmbu build --release
nsmbu profile
```

`nsmbu profile` prints the log path.
Pass a slot (`nsmbu profile 1`), or `--exit-at`, `--load-at`, or `--log`.

Read `[prof]`, `[vulkan perf]`, and `[gx2] frame` in that log.
A missing live thread logs `does not exist yet`.
Load at a later TV frame.
An exited thread in the save is ignored.

On macOS, sample the same command with `sample` (1 ms stacks for every thread).
The "Sort by top of stack" section shows where the CPU time goes.

Canonical addresses are USA v1.3.0 `red-pro2.rpx` (see [names.md](names.md)).

### Profilers

Game sampler (built in):

- Turn on with `NSMBU_GAME_SAMPLE=120`.
  `SIGUSR2` prints a report.
- You get a per-PC histogram and a per-thread table in the game log.
- The log is `nsmbu/logs/*.log`, or the file named by `NSMBU_LOG_FILE`.

`perf` (external):

- Turn on with `nsmbu perf`.
- You get full stacks over every thread.
- The command prints the sample file and the reports.

World-map profiles use the debug boot in [automation.md](automation.md).
`headless_boot.py` changes present mode and resolution, so it is the wrong boot for a settings-matched map profile.

`nsmbu perf` runs the fixed 1-1 scene under `perf record`.
It writes `nsmbu.data`, `game.log`, `report.txt`, and `report_flat.txt` in one directory.
Attach to a live session with `nsmbu perf --attach PID --seconds 30`.
It asks for sudo and sets `perf_event_paranoid` to 1 when the kernel refuses sampling (per boot).

### Read the artifacts

`[gx2] frame N, X swaps/s`, `[gx2] slow swap`, and `[prof]` per-phase ms lines are the first check.
Steady 60 fps holds ~59.9 swaps/s.

A `[game sample]` report counts `pc - binary_base` of the built `nsmbu` binary (usually `build/debug/nsmbu`), CPU-time sampled.
The thread table at the bottom gives the busy share per game thread (`GX2 render` about 60-70%, `game` about 20% is normal).

`nsmbu.data` resolves against the binary by build ID.
Keep that binary unchanged until the data is read.

Name in-binary sample rows with `grep` on the log offset against `decomp/include` and the rules in [names.md](names.md).
Use Linux `perf` when you need full symbolication of mapped libraries.
Reads of guest code live in `build/gen/code_*.c` (`f_XXXXXXXX`).

### Known hotspot map

Linux, Intel Arc + ANV, from 2026-10-13 profiles.

- libc `memcpy` / `memmove` / `memset` loops (~40%) are upload and decode copies.
  The `memcpy@plt` row is the funnel for the same calls.
- `gfxvk::decode_level_fast`, `XXH3`, and `LatteAddrLib::ComputeSurfaceAddr…` are the CPU texture decode, hash, and upload path.
- The vDSO cluster is busy clock reads in deadline waits (`[gx2] slow swap`, acquire wait).
- libc `ioctl` is GPU submissions (i915).
- `futex` / `pthread_cond` are job-queue wakeups.
- `f_02A15500` and `f_02A157FC` are an unnamed guest byte-at-a-time stream loop on the game thread (~5%).
  Name it via [names.md](names.md) before optimizing.

### Fixed-scene benchmark

Use `nsmbu run 1-1` and `NSMBU_STATE_LOAD_AT=700:1` (slot 1) in How to profile for the current NSMBU repro.

`nsmbu bench` opens one game and records a render trace for a named scenario (`nsmbu bench --list`).
For headless save-state A/B comparisons with interleaved variants, the statistics and orchestration helpers live in `tools/bench/bench_lib.py` (unit tests only; not a supported CLI entry point).

## Metal narrow key report

The before side is `NSMBU_MTL_WIDE_SHADER_KEYS=1`.
The after side is the default narrow key.
`NSMBU_SHADER_CACHE` is the `shaders.bin` file, not a directory.
Set `NSMBU_HEADSTART=0` and `NSMBU_SYNC_SHADERS=1`.
Use one Metal binary.
Give each side an empty cache file.
Read the last `[gfx shader key]` line.

This session ran on Linux.
`metal_draw.mm` is not in the Linux build.
No Apple build was available, so the cells below are empty.
Do not fill them from a Vulkan run.

| Metal, empty cache | wide key | narrow key |
|---|---|---|
| 1-1 translations | not measured | not measured |
| 1-1 pipelines | not measured | not measured |
| 1-1 decompile ms | not measured | not measured |
| 1-1 shaders.bin bytes | not measured | not measured |
| 1-1 replay ms | not measured | not measured |
| world map translations | not measured | not measured |
| world map pipelines | not measured | not measured |
| world map decompile ms | not measured | not measured |
| world map shaders.bin bytes | not measured | not measured |
| world map replay ms | not measured | not measured |

Checks, also not measured:

- Verify violations on the narrow 1-1 run: not measured.
  A count above zero fails the change.
- Dumped frames: not compared.
- Old wide-key cache on the narrow key: not replayed.

Commands for a Mac, from the repo root.
`NSMBU_SHADER_CACHE` must be the file path.

```sh
NSMBU_SHADER_CACHE=$WIDE \
NSMBU_MTL_WIDE_SHADER_KEYS=1 NSMBU_HEADSTART=0 NSMBU_SYNC_SHADERS=1 \
NSMBU_STATE_LOAD_AT=700:1 NSMBU_EXIT_AT_FRAME=1100 NSMBU_DUMP_FRAMES=1000 \
NSMBU_RENDERER_RUNTIME=metal \
  python3 tools/scripting/helpers/headless_boot.py shader-key-wide-11
```

`$WIDE` is the wide-key cache file.
Repeat with a second cache file and without `NSMBU_MTL_WIDE_SHADER_KEYS`.
Repeat both for the world map with the same press path and the same dump frames.
For the verify run, add `NSMBU_MTL_SHADER_KEY_VERIFY=1` on the narrow 1-1 cache.
For the old cache, copy the wide-key `shaders.bin` to a new file and start the narrow key on that file.
Compare `frame_1000.png` from the two 1-1 runs.
Keep this lead open until both scenes show fewer translations, the pictures match, the violation count is zero, and the old cache still loads.

## Linux shader-compile Fast, 2026-12-04

Host: Linux, Intel Arc B580 (8086:e20b), Vulkan driver 26.3.1.
Debug binary.
`tools/run/profile.py` loads slot 1 at TV frame 700.
Each side had an empty `NSMBU_VK_SHADER_CACHE` directory and an empty `NSMBU_VK_PIPELINE_CACHE` file.
`NSMBU_RES_SCALE=1`, hidden windows, audio off.
Present cap on this machine is 144 fps.
Off is `NSMBU_BG_SHADERS=0`.
Fast is `NSMBU_BG_SHADERS=fast`.
Both processes crashed with signal 11 at guest `02644620` after the frame 840 report, so the window stops there.
Each side wrote its own log.

File select, still on the 15 title shaders:

| | Off | Fast |
|---|---|---|
| compiles by frame 120 | 15 | 15 |
| total compile | 199.0 ms | 211.1 ms |
| frame 120 | 9.68 ms/frame, 103.3 swaps/s | 9.30 ms/frame, 107.6 swaps/s |
| draws left out | 0 | 9 in 4 frames |
| budget waits | — | 16 ms, 9 ran out |

Course load.
The compile count goes from 15 to 66 on the hitch.

| | Off | Fast |
|---|---|---|
| compiles at frame 720 | 66 | 66 |
| total compile | 1404.7 ms (SPIR-V 1395.7, decompile 8.9) | 1434.3 ms (SPIR-V 1425.2, decompile 9.1) |
| pipeline creates | 44 in 16.3 ms | 44 in 2.0 ms |
| longest swap | 1279.0 ms (swap 713) | 1230.2 ms (swap 716) |
| that swap, shader phase | 1201.3 ms | 468.8 ms |
| that swap, uniform phase | 14.3 ms | 709.4 ms |
| frame 720 window | 19.25 ms/frame, 52.0 swaps/s | 18.70 ms/frame, 53.5 swaps/s |
| shader phase in that window | 10.13 ms/frame | 3.94 ms/frame |
| draws left out | 0 | 62 in 6 frames |
| budget waits | — | 27 ms, 62 ran out |
| exact waits (new or one-off target) | — | 33 |
| `spirv.bin` | 1,060,748 bytes | 1,060,748 bytes |

Settled course, frame 840, compile totals unchanged:

| | Off | Fast |
|---|---|---|
| frame time | 6.95 ms/frame, 144.0 swaps/s, 60.0 logic steps/s | 7.27 ms/frame, 137.6 swaps/s, 59.6 logic steps/s |
| shader phase | 0.20 ms/frame | 0.21 ms/frame |

Fast cut the shader portion of the course-load hitch from 1201 ms to 469 ms and left out 62 draws.
The swap was still 1230 ms. Uniform work on that frame rose from 14 ms to 709 ms. The 120-frame average stayed about 19 ms. After the hitch both sides sit near 7 ms/frame.
Late flip and even present were not compared.
Even present stays off on Linux unless `NSMBU_INTERP_EVEN_PACING=1`.

## Crash-recovery saves stop the picture (2026-11-07)

Release `6dc312c` on Linux (i5-12600KF, Arc B580, Mesa 26.2.6), 2x, FXAA, 165 fps interpolation.
Steady play held about 165 swaps/s and 60 logic steps/s, near 6.06 ms/frame, with under 1 ms of render-thread CPU.

Crash recovery was on (`NSMBU_CRASH_RECOVERY=1` and `nsmbu/states/crash_recovery.cfg`).
`crashrec::service` in `runtime/src/crash/crashrec.cpp` requests a save every 120 seconds.
The automatic slots are 101 and 102 (`kAutoBase` is 100).
`do_save` in `runtime/src/save/savestate.cpp` freezes the guest threads, copies heaps, files, audio, GX2 state, and guest RAM, then thaws the threads.
The swap gap matches that copy.
The disk write runs later on a background thread and does not freeze the picture again.
`flips still pending after 300 ms` is the GX2 drain while the threads stay frozen.

| | World map, after 1-1, ~121 s | Course 1-2, ~242 s |
|---|---|---|
| Capture | 770.0 MB in 814.0 ms | 751.3 MB in 743.8 ms |
| Next swap | 823.8 ms (swap 19654) | 751.4 ms (swap 39353) |
| Disk write | 382.4 MB, 1537 ms later | 383.4 MB, 1608 ms later |

Shorter hitches in the same run were shader work.
Boot swaps of 97 ms and 67 ms landed while the first shaders loaded.
Opening course pack `1-39` took 162 ms and the shader count went from 15 to 66.
Swap 32662 took 335 ms while pipeline create time in the running total jumped from 73 ms to 308 ms.

## Ports from the Wind Waker tree

The ports below come from `vendor/ZeldaWWHDRecomp` at `ee0e94d7` (tag v0.5.3).
v0.5.3 is a Windows setup rename.
Those renderer changes are from v0.5.2.
The v0.6.2 renderer changes this port uses are already in this page.
The Wind Waker host changes this port uses are already in this page.
Save compression, calendar `OSGetTime`, the GameCube adapter, menu pointer, Steam overlay focus, Deck gyro, guest-audio mixing, mod stages, the editor, clouds, cheapib, drawoff, true 60, 90, and 120 logic, the DSP overload patch, and the AX step-clock wait stay in that tree.
Numbers cited from Wind Waker are that game's scenes, on the machines named in `vendor/ZeldaWWHDRecomp/docs/performance.md`.
Repeat a change on 1-1 and the world map before you keep it.

These are already in this port:

- Late flip is the default.
  `NSMBU_VK_READY_FLIP_WAIT=0` or `NSMBU_VK_READY_FLIP_PARK=0` restores the sleep until the next tick.
  On an M3 Max with 15 ms of extra render work, Wind Waker output rose from about 30 flips/s to about 56, and logic steps from about 15/s to about 28/s.
  The same machine with no extra load stayed at 59.9 flips/s.
- The even-present hold (`EvenSchedule` in `runtime/src/hooks/interp_pacing.h`) is on for Android and off elsewhere.
  `NSMBU_INTERP_EVEN_PACING=0` or `1` overrides that.
  The hold is one interval after the previous present, minus 1/128 of that interval.
  A late frame goes out at once, and no frame waits longer than one interval.
  On a Xiaomi 14, frames shown for two refreshes rose from about 67–76% to about 92–96%.
  On a Mac with an uneven test load, that share rose from 49% to 88–97%.
- Shader compile Fast stays off unless `NSMBU_BG_SHADERS=fast`.
  The Linux measurement is above.
  On a Mac with empty caches, Wind Waker shader waits fell from 2.1–3.6 s to 0.4–0.5 s per first visit, and Fast omitted about 810 draws across 38 frames.
  Warm caches omitted none.
- The narrow Metal key is in `runtime/src/gfx/metal/metal_draw.mm`.
  On one Wind Waker Outset route with empty caches, translations fell from 5,782 to 572 and `shaders.bin` fell from 6.8 MB to 0.69 MB.
  An old 82 MB cache still resolved.
  The NSMBU Mac report above is still empty.
- Same-state draw runs join one-instance draws that differ only in vertex-shader uniform block addresses (`NSMBU_VK_BATCH_RUNS`, default on).
  Index runs join consecutive indexed triangle lists and strips (`NSMBU_VK_INDEX_RUNS`, default on).
  `NSMBU_VK_STATS` logs both.
  This is separate from `NSMBU_VK_DRAW_BATCH`, which batches submissions.
- A direct-mapped cache sits in front of the program-use and variant maps.
- Window composition can use a plain shader, skip a clear when opaque quads cover the window, and skip a quad a later opaque quad covers (`NSMBU_VK_PRESENT_TRIM`, default on).
  `0` turns it off.
- On Mali and PowerVR, a draw whose colour targets are a subset of the open pass stays in that pass (`NSMBU_VK_PASS_SUBSET`).
  Other GPUs leave it off.
  `1` forces it on and `0` forces it off.
- A GPU with no depth clamp uses a vertex-shader variant that clamps depth at the near plane.
  `NSMBU_VK_FORCE_DEPTH_CLAMP_EMULATION=1` takes that path on a GPU that has the feature.
  This is the Mali black screen after the first cinematic (#124).
- Hint-stat counters in the write watch update only after a report asks for them.
- On Mac, a pixel shader that writes depth has a second compiled form without that write, used when the pass has no depth buffer.
- `skip_to`, `slot_step_start`, `wait_after_drop`, and `keep_window` live in `interp_pacing.h` and `runtime/test/interp_pacing_test.cpp` covers them.
  The course loop still uses `HoldShed`.
  One logic pass longer than a 60 fps step pauses every in-between frame until eight cheaper passes.
  Wind Waker instead skips only the in-between frames the deficit needs, which took a machine at about 45 fps from about 23 logic steps/s to about 30.
  That gain existed because Wind Waker was still drawing the extra frame.
  `HoldShed` already drops those frames.
- The 4-tap audio resample is `runtime/src/hle/ax_resample.h`.
- Each AX voice uses a 64-phase, four-tap polyphase filter at one of three bandwidth settings before the 32 kHz mix.
  Device output at 48 kHz uses a separate 24-tap, three-phase low-pass filter with a 15 kHz cutoff; it stays flat through 12 kHz and suppresses images from the conversion.
- PPC single-precision loads and stores are checked against the PowerPC Book I v2.01 pseudocode and the IBM 750CL denormal store rule.
  `runtime/test/ppc_f32_exact_test.c` covers named edge values, random double stores, and every single-precision word on load when run with `--exhaustive`; `recomp/test_ppc_f32_exact.py` builds it at `-O0` and `-O2`.
- The shader crash journal is `runtime/src/gfx/vulkan/compile_journal.h`.
- Memory trim is `runtime/src/platform/memory_trim.h`.
  Android `onTrimMemory` calls `MemoryPressure`.
- The chosen-GPU retry is `runtime/src/gfx/vulkan/gpu_start_guard.h`.
- Wayland NVIDIA explicit sync is `runtime/src/platform/wayland_policy.h`.

Leave these in the Wind Waker tree:

- The sun depth peek.
  NSMBU has no matching read.
- CPU vertex conversion (`WWHD_VK_CPU_VERTICES`).
  That path is a driver diagnostic.
- A 40 fps mode as a replacement for the current ladder.
  This port offers 30, 60, 120, 144, 165, 240, and a custom cap from 60 to 1000.
  Add 40 fps later if a 40 Hz or 80 Hz panel needs even refresh counts.
- The surface interval index.
  Wind Waker measured invalidation under 0.30 ms per frame and skipped the index.
  This port already uses a sorted range list.
- A submission pool of eight.
  The measurement kept four, in `runtime/src/gfx/vulkan/backend.h`.
  Eight slots added memory and did not raise the frame rate.
- True 60 fps, cloth, and effect interpolation.
  Those hooks are Wind Waker actors.
- The Windows ARM thread sampler.
  Pull `thread_sampler.cpp` when an ARM Windows machine is the profile target.
- Toon clouds (`runtime/src/gfx/vulkan/clouds.cpp`).
  Course clouds are guest shaders.
  Issue #69 is already fixed on main.
- The host light buffer.
  NSMBU has no host light buffer.
- Faster-rendering holds.
  NSMBU has no hold slot.
  The ring stays at four slots.
- The decomp performance report.
  NSMBU `[prof]` already names the draw phases.
- The CPU `GX2CopySurface` depth bit.
  A depth surface still uses the colour tile order.
- The two-ramp font sharpen.
  USA 1.3.0 glyph shaders compare the sample with 0.5.

Sharpening and vivid colour default off.
Leave both off for a measurement run.
They run on the TV scene after FXAA and before the HUD.

Still gated:

- Dynamic resolution (`vendor/ZeldaWWHDRecomp/runtime/src/dynres.h`) lowers the internal scale while the GPU misses the frame rate.
  The floor is 75% or 50% of the chosen scale.
  The default is off.
  Neighbor scales stay allocated, about 35–55 MB at 1x.
  Add it only for a GPU-bound scene.
  A CPU-bound 1x replay must stay at the chosen scale.
  Include the Wind Waker #728 view rule in that port.
  Issue #109 is one candidate scene.
- Recording Vulkan on a second thread (`record_worker.h`) moves `vkCmd*` calls off the render thread.
  The header defaults off.
  On a Xiaomi 14 the typical frame was about 0.6 ms faster and the slowest 1% of frames were about 3 ms slower.
  Port it only after a phone profile shows the render thread inside Vulkan recording.
  `NSMBU_VK_RECORD_WORKER=1` is the override to measure.
- The texture budget (`texture_budget.h`) releases images the GPU has not sampled recently.
  The goal is GPU memory on a phone.
  It is not a frame-time cut.
  A desktop 1-1 run should not release a texture the next frame samples.

To check a pacing or renderer port, use one Release binary, a warm shader cache, and validation off.
Run three times per side and keep the median.
`[prof]` frame time can swing about 20% between single runs.

1. `nsmbu test replay-1-1` must report `player state matched`.
2. Uncapped `nsmbu replay 1-1` at 1x and at 2x, with immediate present.
3. `nsmbu bench overworld` for the world-map windows.
4. `build/debug/nsmbu --renderer-smoke` after a renderer edit.
5. `runtime/test/interp_pacing_test` after a pacing edit.

## CPU texture decode fast path and parallel save states (2026-10-12)

`perf` (Linux, after `sysctl kernel.perf_event_paranoid=1`) on the slot 3 stage with all-draw phase sampling (`render_prof.cpp` now samples every draw op; regs keep the 1-in-64 mask) showed the GX2 render thread burning ~45% of its samples in `LatteAddrLib::ComputeSurfaceAddrFromCoordMacroTiledCached` with ~13% in `gfxvk::upload_surface` plus xxHash and page faults.
`NSMBU_UPLOAD_PROFILE=1` traced it to two CPU-written surfaces that the game rewrites every frame (2048x512 RGBA8, 4.0 MiB, and a 2048x512, 1.33 MiB mip chain, `TM_2D_TILED_THIN1`), so `decode_level` re-swizzled ~5.4 MiB per frame through the per-texel address math and the game paced at 46-52 logic steps/s.

The Vulkan decode now has two fast paths in `decode_level_fast` (surfaces.cpp), ported from Cemu's `AddrLibFastDecode.h` pattern.
`TM_2D_TILED_THIN1` maps each 8x8 micro tile with one cached `ComputeSurfaceAddrFromCoordMacroTiledCached` call for the tile base and the precomputed `microTilePixelIndexTable` for the in-tile permutation (with the >> 3 in-tile scramble for bpp > 32); `TM_LINEAR_ALIGNED` walks rows directly. mip levels whose xxHash matches the stored per-level hash are not re-uploaded, so a mip chain that only changes its top level skips the other eleven levels.
`NSMBU_DECODE_CHECK=1` runs both decoders and aborts on any difference; it stayed silent over a full 21 s in-stage run, and `--renderer-smoke` plus the 49 ctest suites pass.

Slot 3 in stage (Linux, 16 cores, RelWithDebInfo): lock 60.0 logic steps/s (was 46-52), frame 16.68 ms (was 20.4-21.7), render-thread CPU 6.6 ms/frame (was 9.9-10.0), draw op 6.0 ms/frame (was 9.4), texture phase 5.2 ms/frame (was 8.6), game-thread `DrawDone` wait 5.7 ms/frame (was 12.9).
Save states now win from the parallel capture/restore/memory walk and Linux `mincore` page tracking in `state_memory.h`/`platform/host.h`: restore 262 to 70-85 ms, capture inside the 440-790 ms range with the game frozen.
`NSMBU_STATE_RESIDENT_OFF=1` keeps the old per-call `memory_touched` behavior for comparison.

## Per-mip xxHash reuse on full checks (2026-10-13)

After the register-path work, `nsmbu perf` on 1-1 still spent most GX2 render draw time in the **textures** phase (`XXH3_hashLong_64b_default`, `decode_level_fast`, memcpy, upload).
Decode already skipped mips whose per-level hash matched; a dirty full check still **re-hashed every level** before that decision.

Vulkan `upload_surface` (`surfaces.cpp`) now reuses stored `levelHash[level]` when write-watch is active, the surface is not `dirty`, the level already has a valid hash, and no guest page in that level was written since the prior `watchStamp` (captured before `arm()`).
The combined `contentHash` is still the same FNV mix over per-level hashes; only xxHash work is skipped on stable mips.
Single-level surfaces that rewrite every frame still hash in full.
`ctest` `write_watch` passes.

## Register-state memo and write-watch clock (2026-10-13)

Linux, Intel Arc B580, i5-12600KF (Alder Lake hybrid).
`nsmbu perf` on the fixed 1-1 scene (`nsmbu/states/slot1.bin`, TV frame 700, exit 1100, 25 s `perf record` at 997 Hz, `-e cycles:u`, DWARF stacks).
The pre-change record and the record with the fixes below were kept apart; `build/nsmbu` was unchanged between each record and `perf report`.

`perf` on hybrid Intel CPUs records both `cpu_atom/cycles/u` and `cpu_core/cycles/u`.
The cycle table uses the **P-core** column (`cpu_core`) from `perf report --group` with `--no-children`, summing every row for that symbol (all threads).

Two changes in the per-frame register stream:

- **`gx2::shader_irrelevant`** (`gx2_core.cpp`) answers from a 64 KiB bool table built once on first use from the unchanged predicate (`raw_shader_irrelevant`), instead of three range walks and a modulo per register word.
  Indices past `kNumRegs` still return false.
- **Write-watch sequence** (`write_watch.cpp`): `g_seq` always advanced in lockstep with `g_clock` (one bump per write fault, host write, or hint), so `write_seq()` now returns `g_clock - 1` and each hint, fault, and host write does one atomic RMW instead of two.
  Page stamping is unchanged.

`tools/run/perf.py` passes `--call-graph none` for the flat report (perf 7.0 removed
`--no-callchains`).

| Symbol (P-core sample periods, ~6.9 s / ~5.8 s windows) | before | after |
| --- | ---: | ---: |
| `gx2::shader_irrelevant` | 86.2 M | (below report threshold) |
| `gx2::apply_small_regs` | 230.5 M | (below report threshold) |
| `wwatch::hint` | 23.7 M | 18.2 M |
| `gx2::execute` | 98.5 M | (below report threshold) |

After the memo, `shader_irrelevant` and `apply_small_regs` no longer accumulate enough samples to
name in the flat report; cost moves out of those symbols rather than disappearing from the frame.

Matched `[prof]` window at TV frame 1080 (120 frames, 59.9 swaps/s, 13,004 register writes/frame,
195 draws/frame):

| | before | after |
| --- | ---: | ---: |
| `regs` op ms/frame | 0.72 | 0.37 |
| regs ms per 1000 writes | 0.055 | 0.028 |
| render-thread CPU ms/frame | 9.82 | 5.20 |
| render-thread in ops ms/frame | 9.97 | 5.32 |
| game-thread `DrawDone` wait ms/frame | 8.71 | 4.29 |

At similar register volumes earlier in the run (~8.3–12.5k writes/frame), regs ms per 1000 writes fell about 45–50% (for example 0.42 ms at 8,348 writes to 0.21 ms at 8,348).
Frame time stayed at the vsync ceiling; the gain is lower render-thread op time and more `DrawDone` headroom, not higher swaps/s on this scene.

## Partial upload of the 1-1 CPU texture (2026-10-17)

On 2026-10-17, a Release `nsmbu replay 1-1` run measured a 4.00 MiB texture upload on every logic frame of 1-1.

That was most of the render-thread CPU inside the vsync limit: textures 1.98 ms/frame, render-thread CPU 3.53 ms/frame.

The surface is `TM_2D_TILED_THIN1`.

Write tracking already saw only a few host pages change, and the uploader still hashed, untiled, and copied the whole level.

Vulkan `upload_surface` now keeps a linear copy and a page-to-tile map for a large single-slice thin1 texture (`surfaces.cpp`).

A later frame rehashes only the written pages.

When fewer than 96 pages differ, it retiles those 8x8 blocks and copies those rectangles.

A full rewrite, a scaled image, or any other tile mode still takes the whole-level path.

That path decodes straight into the staging buffer when the fast untile applies, so the temporary image is not cleared and then copied.

`NSMBU_DECODE_CHECK=1` still compares a partial untile with the full decoder.

The renderer smoke test covers a one-page thin1 change, a wide change, and the page update after that wide change.

Release 1-1 pad timeline (now `tools/scripting/replays/course_1_1.py`) on the same machine as the note (i5-12600KF, Arc B580, Mesa 26.2.4), 2x, FXAA, anisotropy, GamePad off, FIFO:

| | before | after (TV frame 2760) |
| --- | ---: | ---: |
| swaps/s | 59.9 | 59.9 |
| textures ms/frame | 1.98 | 0.33 |
| texture upload MiB/frame | 4.00 | 0.00 |
| render-thread CPU ms/frame | 3.53 | 1.68 |
| game-thread DrawDone wait ms/frame | 2.38 | 0.72 |

Frames 1800–2760 stay on the vsync limit.

The replay still reports 7 position mismatches, first at step 1036.

## Uncapped 1-1 replay: texture re-hash and small copies (2026-10-20)

`perf` needs `perf_event_paranoid` at 1 or lower, which this machine does not allow.
The numbers below come from a `SIGPROF` leaf sampler on the thread CPU clock (1 ms) attached with `LD_PRELOAD`, plus the `[prof]` windows of `nsmbu replay --release --uncapped`.

A replay with its position columns stops at the first divergence, so the uncapped runs use a copy of the 1-1 timeline without those columns; it plays all 2420 steps.
The machine and build match the note above, with a warm shader cache.

The render thread was the largest CPU user (about 55% of samples).
Two costs came out of it:

- The 4 MiB CPU texture was hashed on every frame.
  Surface `41410800` is 2048x512 `TM_2D_TILED_THIN1`, one level of 4.00 MiB.
  The game calls `GX2Invalidate` on it every frame, which set `dirty` and made `upload_surface` hash the whole level with XXH3.
  Write tracking showed that none of the written pages had changed, so the hash only confirmed that the image was unchanged.
  `dirty` now tells apart changes that write tracking cannot see (`dirtyOob`: `GX2CopySurface` into the surface, a save-state load) from an invalidation that only announces CPU writes.
  In-band changes therefore use the per-page verdict and the 4 MiB hash is skipped; out-of-band changes still take the whole-level path.
- Small copies went through libc.
  `apply_small_regs` compared and copied every register set with `memcmp` and `memcpy`, twice when a context shadow was bound, and the command queue copied every payload with `vector::insert`.
  Sets of 16 words or fewer now compare and copy word by word, the shadow is written only when a word differs, and small payloads are appended without `insert`.

Frames 1200-3300 of the uncapped 1-1 run, four runs each, medians of the 120-frame `[prof]` windows:

| 2x internal resolution | before | after |
| --- | ---: | ---: |
| render-thread CPU ms/frame | 1.35 | 1.14 |
| textures ms/frame | 0.27 | 0.08 |
| regs ms/frame | 0.42 | 0.36 |
| draw op ms/frame | 0.87 | 0.70 |
| frame time ms | 1.75 | 1.75 |
| swaps/s | 571 | 572 |

At 2x the GPU takes the CPU time that was freed, so frame time does not move.
The same replay at 1x internal resolution is CPU-bound, and there the faster render thread raises throughput:

| 1x internal resolution | before | after |
| --- | ---: | ---: |
| render-thread CPU ms/frame | 1.36 | 1.10 |
| frame time ms | 1.51 | 1.22 |
| swaps/s | 663 | 818 |
| whole run wall time | 6.15 s | 5.81 s |

The capped replay behaves as before: both builds stop at the same divergence, step 17, recorded 600.000 and now 600.100.
`ctest` and `--renderer-smoke` pass.

## Texture change detection (2026-10-06)

The renderers used to re-hash a CPU texture in full only when it was new, invalidated by an exact GX2Invalidate range, or every 64 frames (phased by frame and address); in between they compared 256 sampled words (Metal: of the base level only).
The game changes textures in place without announcing it, so a change between the samples showed up to 63 frames late, and two runs reaching the same scene at different frame counts could render it differently.

Now both renderers use page write tracking (`runtime/src/core/write_watch.cpp`): each full check write-protects the host pages of all the texture's levels and records a stamp; the first CPU write to such a page faults once, the handler stamps the page and makes it writable.
A lookup re-hashes (every byte, every level, xxHash) only when a page carries a newer stamp, or when the game signalled a change (GX2Invalidate on the range, GX2CopySurface into it, a loaded save state).
Unchanged textures cost a stamp comparison per page and no hashing.
Kernel writes into guest memory (FSReadFile's `fread`) are bracketed with `wwatch::HostWrite`, since a protected page would make the read fail with EFAULT instead of faulting.
The sampled check remains only for hosts where page protection is unavailable.
The 300-frame `[gfx]` report (Metal) and the `[vulkan textures]` line (`NSMBU_VK_CPU_ONLY_STATS=1`) show full checks, hashed bytes (Metal), uploads, page write faults and pages protected; `NSMBU_LOG_TEXCHECK=1` (Metal) logs which textures were re-checked because of a write.

## Guest register reloads after calls (2026-10-21)

Functions with calls now keep the guest registers in C locals between calls and reload only the ones a later read needs.
A backward liveness pass over each function's statement graph (`recomp/leaflocal.py`, `NSMBU_RECOMP_NONLEAF_LIVE`, on by default) drops the reloads of registers and float halves that are overwritten before they are read again, and keeps the ones a return, a tail call or a loop-head sync still needs.

The recompiler emits one reload statement per register per call, and the game has 173,463 calls in functions with calls.
`report.txt` therefore counts 2,918,797 reload statements with the pass off and 621,916 with it on: 79% of them are gone.

`NSMBU_RECOMP_NONLEAF_ABI`, an earlier version that also left r0, r11 and r12 in their locals at a call, was removed because both halves break the game.
A generated callee loads `c->r[0]`, `c->r[11]` and `c->r[12]` in its prologue, and 6 and 36 guest functions read r0 and r11 before writing them, so skipping the write-back loses their input (the boot hangs before `[gx2] initialized`).
A callee with calls of its own writes those registers back at its own calls, so skipping the reload leaves the caller a stale copy (SIGSEGV at guest address `00000019`, `lr=02000278`).
In a plain (struct form) recomp, 0 of 84,509 functions read r12 before writing it and 40 read r0 or r11, but a sound skip needs the callee's live-in set at each call site for about 15% of what the live pass already saves.

Release 1-1 timeline, uncapped copy without the position columns, frames 1200-3240, median of the 18 120-frame `[prof]` windows, three runs each:

| | 2x off | 2x on | 1x off | 1x on |
| --- | ---: | ---: | ---: | ---: |
| frame time ms | 2.070 | 2.085 | 1.325 | 1.280 |
| swaps/s | 482 | 480 | 753 | 782 |
| render-thread CPU ms/frame | 1.165 | 1.195 | 1.115 | 1.070 |
| guest-thread `f_*` CPU samples | - | - | 911 | 836 |

Frame time and swaps/s stay inside the run-to-run spread (the medians above are within 4%): the guest thread has slack at 24% of the process CPU and the render thread or the GPU sets the pace (56% busy at 2x, 84% at 1x).
The direct effect is on the guest code.
A 1 ms `SIGPROF` leaf sampler on the thread CPU clock, attached with `LD_PRELOAD`, counts the guest thread's samples in `f_*` code between 881 and 928 with the pass off and between 830 and 884 with it on, about 8% fewer.
That is CPU headroom, not frames, on this machine.

`nsmbu recomp` writes the reload count to `report.txt`; recompile the same tree with `NSMBU_RECOMP_NONLEAF_LIVE=0` for the baseline.
A build with the pass on must still pass `nsmbu test replay-1-1` (`player state matched` in the case log).
`python3 -m unittest recomp/test_leaflocal.py` covers the transform itself.

Three things mislead while measuring this.
The `[prof]` windows for one setting swing up to 20% between runs here, so compare three runs per side and use the medians; a single pair can show a gain that is not there.
`perf` is unavailable (`perf_event_paranoid=4`), which is why the guest CPU number comes from a `SIGPROF` sampler on the thread CPU clock.
`NSMBU_RECOMP_LEAF_POISON=1` fills the locals that a reload would have overwritten with garbage, and it also writes garbage into the `Cpu` struct at every return, so it is good for a short boot and not for a full replay (SIGSEGV at guest address `00000034` with r5-r12 all `DEADBEEF`).

## Unchanged texture binds on the world map (2026-11-03)

`bind_stage` in `runtime/src/gfx/vulkan/draw.cpp` keeps the last sampled view and sampler for each stage and texture unit.
A later draw reuses that view when the seven resource words, the three sampler words, and the depth-compare flag match.
The surface must still be the same image, already in shader-read layout, and not the current color or depth target.
A GPU-written surface and a feedback copy still take the full path.
`upload_surface` still runs once in a frame when that surface has not been checked yet.

Debug `nsmbu bench load-overworld` on this machine (Arc B580), one run each, mean of the six map windows at frame 3240 and later:

- textures: 0.62 ms/frame before, 0.38 ms/frame after
- frame time: 7.52 ms before, 7.26 ms after
- swaps: 133.1/s before, 137.7/s after

The scene reached `CourseSelect from save`.
`build/debug/nsmbu --renderer-smoke` passed.
One pair can still move with the run.
On this machine a single setting can swing about 20% between runs.

## Five world-map CPU skips (2026-11-03)

After the texture-bind reuse above, the next costs on the same map windows were register ingest, uniform packing, vertex recording, shader lookup, and the remaining texture-bind work.

- A whole ALU-constant register write is copied in one step.
  `gx2::g_uniform_pack_gen` advances only when a word that feeds the packed uniform block changes.
  The per-word register loop stays on the existing one-byte irrelevant table.
  A second class table made that loop slower on the world map, so it is not used there.
- A stage skips `pack_uniforms_into` when that generation, the shader, and the scale factors match, and the shader has no guest remapped uniform buffers.
  Texture scales are still written after the skip.
- A pixel shader last-hit ignores primitive type.
  A vertex shader last-hit still requires it, because vertex linkage uses point sprites and one Cemu primitive bit.
- Each vertex attribute reuses the last cached upload when the address, the copied size, the buffer-cache epoch, and the write-watch sequence match.
  The cache entry stays marked in use so an idle sweep does not drop it.
- An index bind is recorded only when the buffer, offset, or index type changes.
- A texture whose resource words still name the stored image skips the surface lookup.
  Alias tests stay a direct compare against the current color and depth images.
  A hash map of those answers was slower than the compare.

`register_class_test` checks the irrelevant-register predicate.
`build/debug/nsmbu --renderer-smoke` passed after the final edit.

The same six map windows, one debug run after dropping the class table and the alias map:

- regs 1.26 ms/frame, uniforms 0.62, record 0.53, shader 0.49, textures 0.44
- frame time 8.09 ms, 123.8 swaps/s

That single run is slower than the 7.26 ms texture-bind run above.
Draw and register counts were also higher in the later windows.
One run on this machine can swing about 20%.

## Settled world-map render CPU (2026-11-03)

The overworld bench is limited by the render thread.
GPU wait stays at 0.
Four skips target the time that was still left after the texture-bind reuse:

- A register packet of 16 words or fewer returns when it matches `g_regs` and the shadow.
  A packet that differs still takes the word loop.
- A stage reuses its last descriptor set when the shader, the uniform-pack generation, the texture slots, and the color and depth targets match.
  A surface that has not been checked this frame is still uploaded.
  A guest uniform block also requires the write-watch sequence and the buffer-cache epoch to match.
  A shader with remapped uniform buffers stays on the full path.
- Viewport, scissor, and depth-bias math is skipped when the guest words, the target size, and the aspect flags match.
  Viewport and scissor Vulkan calls still run when the command buffer has not seen that state.
  Depth bias is sent on every draw that enables polygon offset, so a pipeline bind cannot leave that bias at zero.
- `GX2Invalidate` matches a sorted list of surface ranges instead of walking every surface.

`build/debug/nsmbu --renderer-smoke` passed.
Three `nsmbu bench overworld` runs scored 7.40 ms, 7.46 ms, and 7.52 ms per frame.
The median run is 7.46 ms/frame, 134.3 swaps/s, and 4.14 ms of render-thread CPU.
The earlier settled run on this machine was 8.05 ms/frame, 124.2 swaps/s, and 4.99 ms of render-thread CPU.

Across those six windows, regs fell from 1.26 ms/frame to 0.96 ms/frame.
Invalidate fell from 0.30 ms/frame to 0.02 ms/frame.
Uniforms are 0.56 ms/frame, record 0.46 ms/frame, and textures 0.39 ms/frame.
The other two runs were 7.40 ms (render 4.08 ms) and 7.52 ms (render 4.22 ms).
Frame time still moves with how many draws the window has.

## Uncapped 1-1 register and shader lookup (2026-11-06)

Release 1-1 timeline, 1x, immediate present, uncapped, `NSMBU_PROFILE=1`.
Windows are the 120-frame `[prof]` reports from TV frame 1440 through the end of the course.
The player path matched on every run.

A 1 ms thread-CPU sampler on the run before the change put 42% of samples on the GX2 render thread.
The hottest named leaves there were `gx2::apply_regs` (137) and `gfxvk::vk::program_hash` (122).
`gfxvk::draw` had 79 and `bind_stage` had 71.
`f_02A15500` (204) and `f_02A157FC` (166) sit off that thread and do not set the frame time.
The render thread was 0.89 ms of a 1.00 ms frame.

Cuts:

- Shader-key bit tests use a table filled once from `vulkan_shader_key_mask`.
- A register packet of 16 words or fewer compares the words in the function.
- `program_hash` keeps 128 slots and probes four of them.
  The hash is still recomputed on the first use of that program in a frame.
- The viewport memo reads `wwatch::write_seq` only when the vertex shader has a guest uniform buffer.

One run before the change, then three runs after.
The first of those three also had the sampler attached.

- Frame time: 1.00 ms before, 0.92 ms after (median).
- Swaps: 995/s before, 1091/s after.
- Registers: 0.32 ms before, 0.27 ms after.
- Draw: 0.60 ms before, 0.57 ms after.
- Shader lookup: 0.10 ms before, 0.09 ms after.

The three after runs were 0.88, 0.92, and 0.95 ms/frame.
Register time was 0.27, 0.27, and 0.28 ms. `build/release/nsmbu --renderer-smoke` passed.

A later count on the same replay, through TV frame 3600, showed 23.5 million register packets.
19.7 million matched the register file already.
18.7 million were a single word.
Returning from `apply_regs` on that one-word match, and mapping vertex semantic ids through a 256-entry table, left frame time in the same band.
Two runs were 0.88 ms and 0.92 ms. Skipping the apply call from the display-list walker, while the value compare still ran, cut the timed register bucket from 0.27 ms to 0.14 ms and left frame time at 0.92 ms and 0.94 ms. That walker skip is not in the tree.
The timed bucket had moved, and the frame had not.

## Hidden GamePad picture (2026-11-03)

`DualScreenMethodTreeMgr::drawBtm` (`0x029FD94C`) is the GamePad method tree.
The TV tree (`drawTop`) finishes first and does not sample that frame's GamePad targets.
When the GamePad screen is off, or a window/pip is hidden, the port returns before `drawBtm`.
Auto mode and the full GamePad view still draw it.

The same 165 fps settings boot (`nsmbu/settings.ini`, 2x, FXAA, GamePad mode off), one run each, `[prof]` windows from frame 3600 through 5160 except the frame-dump window at 4560:

- before: 134–146 swaps/s, about 6.9–7.5 ms/frame, about 350–415 draws/frame
- after: 164–165 swaps/s, 6.06–6.10 ms/frame, about 145–160 draws/frame

The panel mode in that boot is 164.99 Hz.
`build/debug/nsmbu --renderer-smoke` passed.
TV frame 4500 on Acorn Plains matches the earlier capture on the path, pipes, castle, and HUD.
Pixels that differ are the moving leaves, flowers, water, and characters.
