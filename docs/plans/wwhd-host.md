# Host changes worth taking from Wind Waker

Reviewed `vendor/ZeldaWWHDRecomp` at `0ba6a4bc` (tag v0.6.2, 2026-12-10).
The submodule is at that tag.

Renderer work from v0.5.3 through that tag is in [Wind Waker v0.6 renderer ports](wwhd-v0.6-renderer.md).
Pacing, draw runs, and the gated renderer items are in [performance.md](../developer/performance.md).
The 4-tap resample, the shader crash journal, memory trim, the chosen-GPU retry, and Wayland explicit sync are already in the port.
They are on the already-in list in that same page.
The item below is the host change still open.
Wind Waker mods, the world editor, true 60 and 90 logic, and actor hooks stay in that tree.

Numbers from Wind Waker are that game's measurements, named in its changelog and in `vendor/ZeldaWWHDRecomp/docs/performance.md`.

## Setup should stop when Android keeps killing it

NSMBU `SetupService.onStartCommand` returns `START_STICKY`.
Android starts that service again after it kills the process.
The setup screen text says an interrupted command restarts.

Wind Waker #999 records each kill, logs Android's reason, compiles with one process after a kill during compilation, and stops after three kills in the same step.
`SetupRestartPolicy.java` is that rule.

Read one phone log of a setup that never finishes before copying the cap.
If the log shows a silent restart loop, port the cap and the reason text.
The checkpoint files NSMBU already writes stay the resume point.

Stopped.
No phone is attached.
`adb devices` lists none.
The setup logs on this machine are desktop installer logs.
None of them is a phone log of a setup that never finishes.
The cap was not added.

## Already covered

These stay on the lists that already name them:

- Log queue, sharper text, FXAA before the HUD, CAS, vivid colour, Android core choice, and the dynamic-resolution view fix.
  [Wind Waker v0.6 renderer ports](wwhd-v0.6-renderer.md).
- Late flip, even present, shader-compile Fast, narrow Metal keys, draw runs, present trim, and pass subset.
  [performance.md](../developer/performance.md).
- Record worker, texture budget, and dynamic resolution.
  Gated in that same page.
- `glob.escape` on the decomp hook search.
  `tools/decomp_build/gen.py` already escapes the hooks directory.
  Wind Waker #997 was the same class of bug for an install folder whose name contains brackets.

## Leave these

- Save compression.
  NSMBU writes LZ4 blocks.
  Wind Waker v3 frames are 64 KiB zstd.
  The crash-recovery hitch in [performance.md](../developer/performance.md) is the frozen copy of guest RAM, about 750 MB in 750 to 820 ms.
  The later disk write does not freeze the picture.
  A new frame format does not shorten that copy.
- Calendar `OSGetTime` (`os_time.h`).
  Wind Waker stamps saves with that clock.
  NSMBU `OSGetTime` returns the guest timebase.
  Change it when a save date on the file select is wrong.
- GameCube adapter HID (`gc_adapter_hid.h`).
  macOS was handing those adapters to GameController with the wrong buttons.
  Bring it when a macOS report shows that.
- Menu pointer, Steam overlay focus, and Deck gyro.
  Those follow Wind Waker menus and Steam Input.
- Guest-audio stream mixing, mod stages, the editor, clouds, cheapib, drawoff, and true 60, 90, and 120 logic.
- The DSP overload patch.
  It writes a Wind Waker data address.
  Leave that address in that tree.
- The AX step-clock wait.
  `frame_thread` sleeps until the next 3 ms tick, and a stall longer than 30 ms drops the backlog.

## How to check a change you do keep

Use the checks at the end of the renderer port note for a picture or frame-time change.
Linux on this machine can check Vulkan.
A phone check waits until the Android setup cap is the change.
