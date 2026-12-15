# Import Wind Waker HDR output

The source is `vendor/ZeldaWWHDRecomp` at `0ba6a4bc` (tag v0.6.2).
Wind Waker describes the map in `vendor/ZeldaWWHDRecomp/docs/hdr.md`.
The math is `vendor/ZeldaWWHDRecomp/runtime/src/gfx/hdr.h`.
Copy that host map into this port.
Leave the gitlink where it is.
The control stays off until the player turns it on.

This setting is in the port.
The player steps are on [HDR output](../features/hdr.md).

[Issue 129](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/129) asks for HDR.
This plan does not post on that issue.

## The picture stays SDR

The game writes an 8-bit TV buffer, `R8G8B8A8_UNORM`.
`GX2CalcTVSize` stores 4 bytes for each pixel.
The port shows that buffer.
The HDR map runs after the buffer is finished.
The map cannot restore light that the game clipped.
The engine pass `hdr_compose` still ends in that 8-bit buffer.

## The setting

The control is **Settings → Graphics → HDR output**.
The default is **SDR**.
Windows Vulkan and desktop Linux Vulkan can select **HDR**.
The TV window is the HDR window.
The GamePad window stays SDR.
Metal, Android, and macOS stay SDR.

Save these keys in `settings.ini`.
Absent keys keep the defaults in `hdr.h`.

| Key | Values | Default |
| --- | --- | --- |
| `hdrEnabled` | `0` SDR, `1` HDR | `0` |
| `hdrFormat` | `0` Auto, `1` scRGB, `2` HDR10 | `0` |
| `hdrSdrCurve` | `0` Gamma 2.2, `1` Gamma 2.4, `2` sRGB | `0` |
| `hdrPaperWhite` | 80 to 500 nits | 240 |
| `hdrPeakAuto` | `1` auto, `0` manual | `1` |
| `hdrPeak` | 200 to 4000 nits | 1025 |
| `hdrExposure` | -3 to 3 EV | 0 |
| `hdrHighlights` | 0 to 1 | 0 |
| `hdrMenuWhite` | 80 to 500 nits | 160 |

When `hdrEnabled` is `0`, the TV swapchain stays `B8G8R8A8_SRGB`.
The present shader gets `hdrWhite` 0.
That value skips the map.
Auto prefers scRGB.
HDR10 is the fallback when the surface has no scRGB format.

## One change from Wind Waker

Wind Waker starts exposure at -0.32 and highlight expansion at 0.32.
Those values brighten the Wind Waker sun.
This game has no such highlight to lift.
Start exposure at 0 and highlight expansion at 0.
Paper white stays 240 nits.
Menu white stays 160 nits.
Peak stays 1025 nits when auto peak has no headroom.
Auto peak stays on.
The slider limits stay the Wind Waker limits.
`hdr::map` and `hdr::encode_pq` stay the same functions.

## Copy these files

- `runtime/src/gfx/hdr.h`. Rename the guard `WWHD_HDR_OUTPUT` to `NSMBU_HDR_OUTPUT`.
- `runtime/src/platform/windows_hdr.h` and `windows_hdr.cpp`.
- `runtime/tools/hdr_test.cpp` to `runtime/test/hdr_test.cpp`.

Link `windows_hdr.cpp` only on Windows.
Add it in `CMakeLists.txt` next to the other Windows platform files.
`hdr.h` is a header.
Every platform can include it.
The test target is `hdr_test`, beside `window_title_test`.
The CTest name is `hdr_output_math`.
The test needs no GPU and no display.

## 1. Save the setting

Load the keys in `load_saved_options` in `runtime/src/gfx/vulkan/overlay_sdl.cpp`, beside `fxaa`.
Draw the block in `runtime/src/overlay/overlay.cpp` after the Effects heading.
Compile that block only under `NSMBU_HDR_OUTPUT`.
Hide the block on Metal, on Android, and on macOS.
When the driver offers no HDR format, show the Wind Waker note and stay on SDR.

The first radios are **SDR** and **HDR**.
The format radios are **Auto**, **scRGB**, and **HDR10**.
The format radios apply only while HDR is on.
Copy the Wind Waker notes for no HDR format, for HDR off on the display, and for a Wayland restart.

Disable these sliders while SDR is selected:

- SDR curve. Gamma 2.2, Gamma 2.4, or sRGB.
- Paper white.
- Automatic peak brightness.
- Peak brightness, while automatic peak is off.
- Exposure.
- Highlight expansion.
- Settings menu brightness.

## 2. Choose the swapchain

Change `make_swapchain` in `runtime/src/gfx/vulkan/backend.cpp`.
Select an HDR format only for the TV screen.
Call `hdr::resolve_output()` first.
Auto prefers scRGB: `VK_FORMAT_R16G16B16A16_SFLOAT` and `VK_COLOR_SPACE_EXTENDED_SRGB_LINEAR_EXT`.
HDR10 uses `VK_COLOR_SPACE_HDR10_ST2084_EXT` and a 10-bit UNORM format.
Copy `hdrCandidate` from the Wind Waker `backend.cpp`.
The format must support a color attachment.
The format must support `VK_FORMAT_FEATURE_BLIT_DST_BIT`.
Enable `VK_EXT_swapchain_colorspace` on the instance when the driver lists it.
Wind Waker adds that extension beside the other instance extensions.
Enable `VK_EXT_hdr_metadata` on the device when the driver lists it.
Send `hdr::metadata` on the TV swapchain when that extension is present.
Recreate the TV swapchain when `hdrEnabled` or `hdrFormat` changes.
Leave the GamePad swapchain on the SDR format.

## 3. Put the curve in the present shader

The curve is in Wind Waker `runtime/src/gfx/vulkan/present.cpp`.
Add the same HDR fields to the NSMBU push-constant struct.
Wind Waker `PresentImageParams` is 48 bytes, with `hdrSdrCurve` at offset 40.
`hdrWhite` 0 skips the curve.
Pass 0 while the setting is off.
Grow `static_assert(sizeof(PresentParams)==32)` with the new struct.
HDR needs `draw_present_screen`.
If `draw_present_screen` returns false, keep the SDR swapchain.
Then set `hdr::fellBackToSdr`.
HDR10 draws into an FP16 scRGB image.
A second pass writes the PQ code.
Copy that pass from Wind Waker.
Do not write a new curve.
Scale the settings overlay by menu white over 80 nits while HDR is on.
Screenshots stay on the SDR scan.
`record_screenshot` already writes an 8-bit image.
Leave that path on the scan.

## 4. Read Windows HDR and request Wayland

On Windows, read the monitor HDR state from DXGI in `windows_hdr.cpp`.
Do not use the SDL HDR flag for that decision.
`hdr::windows_display` already encodes the rule.
On Linux, a saved HDR choice may need the Wayland driver.
Set `SDL_HINT_VIDEO_DRIVER` to `wayland,x11` before `SDL_Init` when `hdr::wayland_for_hdr` is true.
Skip the hint when `SDL_VIDEO_DRIVER` is already set, when `WAYLAND_DISPLAY` is unset, or under gamescope.
Put that hint in Vulkan `init()` in `backend.cpp`, before `SDL_Init`.

## 5. Write the player notes after the setting works

Add this note under `## [Unreleased]` in `CHANGELOG.md`, under New. Follow the changelog skill.

> **HDR output.** On Windows and Linux, Settings → Graphics → HDR output can send the TV window as HDR. The control stays off until you turn it on.

Add `docs/features/hdr.md`.
Link that page from `docs/features/README.md`.
State the default, the two formats, paper white, and highlight expansion.
State that screenshots stay SDR.
Delete the plan pointer in [wwhd-host.md](wwhd-host.md) when the setting lands.

## Checks

`hdr_test` passes with no display.
With the setting off, the TV swapchain log still names `B8G8R8A8_SRGB`.
With the setting off, a title-screen present dump matches the build from before this change.
`--renderer-smoke` passes.
Port the Wind Waker offscreen readback if you change the present shader.
That readback compares the shader with `hdr::map` and `hdr::encode_pq`.
It needs a Vulkan device.
It does not need an HDR panel.
An HDR panel with system HDR on is the picture check.
This machine has no HDR panel.
Say that in the change note.

## Leave these out

Do not change guest color buffers.
Do not add a Metal HDR path.
Do not add Android HDR.
Do not make the GamePad window HDR.
Do not import CAS or vivid colour in this change.
Those controls have a separate plan in [wwhd-v0.6-renderer.md](wwhd-v0.6-renderer.md).
If they land later, run them on the SDR scan before this map.
