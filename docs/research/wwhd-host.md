# Host changes worth taking from Wind Waker

Reviewed `vendor/ZeldaWWHDRecomp` at `0ba6a4bc` (tag v0.6.2, 2026-12-10).
The parent gitlink is still `19621fe2`.
This note does not move it.

Renderer work from v0.5.3 through that tag is already listed in [Wind Waker v0.6 renderer ports](wwhd-v0.6-renderer.md).
Pacing, draw runs, and the gated renderer items are in [performance.md](../developer/performance.md).
The items below are the rest of the host runtime.
Wind Waker mods, the world editor, true 60 and 90 logic, and actor hooks stay in that tree.

Numbers from Wind Waker are that game's measurements, named in its changelog and in `vendor/ZeldaWWHDRecomp/docs/performance.md`.

## The mix still draws straight lines

`runtime/src/hle/ax.cpp` `decode` interpolates a voice with a straight line between two samples.
`FILTER_LINEAR` and `FILTER_TAP` share that line.
`FILTER_NONE` takes the sample as it is.
A new voice starts as `FILTER_TAP`.

`AXSetVoiceSrcType` maps the first two Cafe types the same way Wind Waker does: 0 is none, and 1 is linear.
Types 2, 3, and 4 are the DSP 4-tap strengths (8 kHz, 12 kHz, and 16 kHz).
NSMBU stores all three as `FILTER_TAP`, then draws the same line.
`AXSetVoiceSrc` keeps two history samples.
The DSP record holds four.

`upsample` is the same two-point blend Wind Waker replaced.
Two thirds of one sample and one third of the next produce three output samples for every two input samples, from the 32 kHz mix to the 48 kHz device.

Wind Waker commit `9add5573` (#995) is `runtime/src/hle/ax_resample.h`.
The voice filter is a 4-tap windowed sinc, 64 phases, with three cutoffs.
The 32 kHz to 48 kHz step is a 72-tap polyphase low-pass.
Their changelog says the straight line took 1 to 3.5 dB off at 6 to 14 kHz and mirrored the highs above 16 kHz.
`ax_linear()` keeps the old line for a comparison.

Bring the tables and the four history samples.
A voice save must still load when those two extra samples are absent.
Treat them as zero.
Keep an environment switch that restores the line, next to the other audio switches in `runtime/src/core/env.h`.

The DSP overload patch in `dsp_overload_guard.h` writes a Wind Waker data address.
Leave that address in that tree.
Look for the same "kill DSP channel" behaviour only if a stall here stops a looping sound.

The step-clock wait in Wind Waker `ax.cpp` (commit `513568b4`) matters when AX frames run with no gap.
NSMBU `frame_thread` always sleeps until the next 3 ms tick, and a stall longer than 30 ms drops the backlog.
That wait stays in the Wind Waker tree.

## A shader that crashes the driver should not crash the next start

`vendor/ZeldaWWHDRecomp/runtime/src/gfx/vulkan/compile_journal.h` records the shader or pipeline a thread is compiling.
If that thread crashes inside the driver or glslang, the next start leaves that compile out.
The list resets when the GPU, the driver, or the runtime build changes.
Wind Waker took this from an Android fork after a Huawei Maleoon 910 abort in the driver compiler.

NSMBU has no journal.
Shader warm and first-scene compiles already show up as start failures.
Port the journal at the Vulkan compile entry and the glslang entry, with the same test shape as `compile_journal_test.cpp`.
A draw whose pipeline was left out is omitted.
That is the same outcome as shader-compile Fast omitting a draw.

## Android can ask the renderer to free images

`SDLActivity.onTrimMemory` in the NSMBU app calls `nativeLowMemory` and returns.
Nothing in `runtime/src` handles that call.

Wind Waker `runtime/src/platform/memory_trim.h` merges requests from any thread.
The render thread takes the strongest request once per frame.
A light trim frees textures idle for 600 frames, pipelines no draw has used, and spare dynamic-resolution images.
A full trim keeps only what the last few frames drew.
Save states refuse to start when free memory sits under the system's low-memory line.

Port the request and the Android callback.
Free images with the texture-budget rules already gated in [performance.md](../developer/performance.md).
A desktop 1-1 run must not release a texture the next frame samples.
Dynamic-resolution images exist only after that gated port.

## A chosen GPU that cannot show the window

NSMBU picks a GPU in `runtime/src/gfx/vulkan/device_choice.h` and logs `[vulkan] chosen GPU`.
On Android, `VK_ERROR_SURFACE_LOST_KHR` sets `surfaceLost`.
On other systems that result fails the frame through `vk_check`.

Wind Waker `runtime/src/gfx/vulkan/gpu_start_guard.h` (#309) covers a Linux hybrid laptop.
The chosen NVIDIA GPU creates a device, then the first acquire fails because the window surface belongs to the GPU that drives the screen.
It retries once with a new surface.
If that fails, it clears the saved GPU, restarts, and tells the player once.
A start that dies before any picture does not keep that GPU for the next start.

Port the pure decisions and their test.
Apply them when the player, or `NSMBU_VK_GPU`, chose a device.
Automatic choice stays as it is.

## Setup should stop when Android keeps killing it

NSMBU `SetupService.onStartCommand` returns `START_STICKY`.
Android starts that service again after it kills the process.
The setup screen text says an interrupted command restarts.

Wind Waker #999 records each kill, logs Android's reason, compiles with one process after a kill during compilation, and stops after three kills in the same step.
`SetupRestartPolicy.java` is that rule.

Read one phone log of a setup that never finishes before copying the cap.
If the log shows a silent restart loop, port the cap and the reason text.
The checkpoint files NSMBU already writes stay the resume point.

## Wayland and NVIDIA explicit sync

Before Vulkan loads, Wind Waker sets `__NV_DISABLE_EXPLICIT_SYNC=1` when the session is Wayland and the variable is unset (`wayland_policy.h`, `wayland_startup.cpp`).
NVIDIA driver 575 and newer otherwise disconnect the surface.
A value the player set is left alone.

That assignment is the piece to take.
The rest of `wayland_startup.cpp` talks to Wayland for display scale.
Copy that only when a Wayland scale bug shows up here.

## Already covered

These stay on the lists that already name them:

- Log queue, sharper text, FXAA before the HUD, CAS, vivid colour, Android core choice, and the dynamic-resolution view fix. [Wind Waker v0.6 renderer ports](wwhd-v0.6-renderer.md).
- Late flip, even present, shader-compile Fast, narrow Metal keys, draw runs, present trim, and pass subset. [performance.md](../developer/performance.md).
- Record worker, texture budget, and dynamic resolution. Gated in that same page.
- `glob.escape` on the decomp hook search. `tools/decomp_build/gen.py` already escapes the hooks directory. Wind Waker #997 was the same class of bug for an install folder whose name contains brackets.

## Planned

- HDR output. Follow [hdr.md](hdr.md). The control stays off until the player turns it on.

## Leave these

- Save compression. NSMBU writes LZ4 blocks. Wind Waker v3 frames are 64 KiB zstd. The crash-recovery hitch in [performance.md](../developer/performance.md) is the frozen copy of guest RAM, about 750 MB in 750 to 820 ms. The later disk write does not freeze the picture. A new frame format does not shorten that copy.
- Calendar `OSGetTime` (`os_time.h`). Wind Waker stamps saves with that clock. NSMBU `OSGetTime` returns the guest timebase. Change it when a save date on the file select is wrong.
- GameCube adapter HID (`gc_adapter_hid.h`). macOS was handing those adapters to GameController with the wrong buttons. Bring it when a macOS report shows that.
- Menu pointer, Steam overlay focus, and Deck gyro. Those follow Wind Waker menus and Steam Input.
- Guest-audio stream mixing, mod stages, the editor, clouds, cheapib, drawoff, and true 60, 90, and 120 logic.

## How to check a change you do keep

Use the checks at the end of the renderer port note for a picture or frame-time change.
An audio change needs unit tests for the tap tables, plus one title-screen recording with the line and one with the filter.
A crash-journal change needs a test that marks one compile and skips it on the next open.
Linux on this machine can check Vulkan and the audio tables.
A phone check waits until the Android items are the ones you are changing.
