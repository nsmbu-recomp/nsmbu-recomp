# Environment flags

Catalog of every `NSMBU_*` **flag** in `runtime/src/core/env.h`.
A flag is on when the variable is set to a non-zero value (Settings → Debug uses `1`).
Value variables (paths, numbers, timelines) are not listed here; see [env.md](env.md).

Restart the game after a change. Names set in the shell or installer at launch stay locked for that run.
See the [Debug tab](env.md#debug-tab) section for how choices are saved under `dbg.*` in `settings.ini`.

## Player-facing shortcuts

Most players should use normal Settings and the top of Settings → Debug:

- **Logs** — Performance, Graphics, Input, Audio, Stalls (do not set the matching `NSMBU_LOG_*` flags by hand).
- **Collision viewer** and **world-map settings** — dedicated controls, not this table.
- **Advanced** — a small curated set (no GamePad window, save-state disk mode, Vulkan validation, and the like).
- **Fast forward**, **edge smoothing (FXAA)**, **anisotropic filtering**, and the other choices that already have a Settings control stay on those tabs.
  Debug does not list them.
  A shell value still overrides that control for one start.

Use this table when a developer doc, issue reply, or script names a specific flag.
Settings → Debug only lists rows tagged `debug` in `env.h`, not every flag in this file.

## Session

Paths, profiling, and thread policy for this process.

| Variable | Debug label | Effect |
| --- | --- | --- |
| `NSMBU_LOG_SYNC` | Write the log on the caller | Writes each log line on the caller instead of the log writer thread. |
| `NSMBU_STATUS_LOG` | Log scene and UI changes as [status] | Writes a [status] line when the scene, pack, map, course, overlay, or menu focus changes. A live scripting listener also turns this on. |
| `NSMBU_NO_QOS` | No quality of service | Skips host quality-of-service boosts for game threads. |
| `NSMBU_NO_SCHED` | No thread scheduler | Turns off the custom thread scheduler and uses platform defaults. |

## Display

Windows, aspect, and graphics overrides. Many mirror Settings → Graphics or Display.

| Variable | Debug label | Effect |
| --- | --- | --- |
| `NSMBU_HIDDEN_WINDOWS` | Hide the windows | Starts with SDL windows hidden (automation and headless runs). |
| `NSMBU_NO_GAMEPAD` | No GamePad window | Does not open the GamePad / second-screen window. |
| `NSMBU_DRC_AUTO_LOG` | Log the GamePad auto mode | Writes GamePad auto-attach decisions to nsmbu.log. |
| `NSMBU_ASPECT_LOG` | Log aspect changes | Writes aspect-ratio hook changes to nsmbu.log. |
| `NSMBU_ANISO` | Anisotropic filtering | Forces anisotropic filtering on for this start (overrides the saved Graphics choice). *(Settings has this control. Debug does not list it)* |
| `NSMBU_FXAA` | FXAA | Forces FXAA on for this start (overrides the saved Graphics choice). *(Settings has this control. Debug does not list it)* |
| `NSMBU_FXAA_HUD` | Smooth the HUD with FXAA | Smooths the whole picture, including the HUD, instead of smoothing the 3D scene before the HUD. |
| `NSMBU_AVOID_FASTEST_CORES` | Keep off the fastest cores | Keeps the game off the fastest cores for this start (overrides the saved Graphics choice). *(Settings has this control. Debug does not list it)* |
| `NSMBU_UNCAPPED` | Fast forward | Fast forward: one guest logic step per picture with no frame cap (see [Frame rate](framerate.md#interpolation-variables)). *(Settings has this control. Debug does not list it)* |
| `NSMBU_COLLISION_VIEWER` | Collision viewer | Draws course collision and actor hitboxes over the picture. Prefer Settings → Debug → Collision Viewer. *(Settings has this control. Debug does not list it)* |

## Input

Controllers, replay, and input logging.

| Variable | Debug label | Effect |
| --- | --- | --- |
| `NSMBU_NO_HOST_INPUT` | No host input | Ignores keyboard, mouse, and gamepad from the host (scripted runs and shader warm). |
| `NSMBU_NO_CONTROLLERS` | No controllers | Does not open host controller devices. |
| `NSMBU_ANDROID_KEYBOARD` | Android keyboard | Shows the Android software keyboard when the game asks for text. |
| `NSMBU_CONTROLS_SELFTEST` | Controls self-test | Runs the on-screen controls overlay self-test at startup. |
| `NSMBU_SHOW_CONTROLS` | Show the controls window | Opens the on-screen controls debug window. |
| `NSMBU_LOG_BUTTONS` | Log buttons | Logs controller button changes to nsmbu.log. Same detail as Settings → Debug → Logs → Input. |
| `NSMBU_REPLAY_TRACE` | Trace the replay | Logs verbose replay timeline events while a replay file runs. |
| `NSMBU_GYRO_LOG` | Log gyro | Logs gyro samples to nsmbu.log. Covered by Settings → Debug → Logs → Input. |
| `NSMBU_RUMBLE_LOG` | Log rumble | Logs rumble device state to nsmbu.log. |
| `NSMBU_LOG_RUMBLE` | Log rumble calls | Logs each rumble call from the guest to nsmbu.log. Covered by Settings → Debug → Logs → Input. |

## Audio

Output mode and AX diagnostics.

| Variable | Debug label | Effect |
| --- | --- | --- |
| `NSMBU_NO_AUDIO` | No audio | Disables audio output and skips most audio work. *(Settings has this control. Debug does not list it)* |
| `NSMBU_AX_STATS` | AX voice stats | Periodically logs AX voice statistics to nsmbu.log. |
| `NSMBU_VOICE_RATE` | Log the voice rate | Logs voice playback rate to nsmbu.log. Covered by Settings → Debug → Logs → Audio. |
| `NSMBU_HOOK_CHECK` | Check audio hooks | Validates audio hook layouts at startup (developer sanity check). |
| `NSMBU_AX_LINEAR` | Straight-line audio | Uses the straight-line AX resampling path instead of the default curve. |

## Interpolation

In-between frame research toggles (see [framerate.md](framerate.md)).

| Variable | Debug label | Effect |
| --- | --- | --- |
| `NSMBU_INTERP_NO_REPEAT` | No repeated interpolation frames | Does not emit duplicate in-between frames when the blend weight is unchanged. |
| `NSMBU_INTERP_PASS_STATS` | Interpolation pass stats | Logs interpolation pass counts while in-between frames are active. |

## Saves

Save states, crash recovery, and portable loads.

| Variable | Debug label | Effect |
| --- | --- | --- |
| `NSMBU_STATE_DEBUG` | Save state debug | Logs extra detail during save-state load, save, and resize. |
| `NSMBU_STATE_RESIDENT_OFF` | Keep save states out of RAM | Keeps save-state files on disk instead of mapping them resident in RAM. |

## Capture

Screenshots and frame dumps for compare runs.

| Variable | Debug label | Effect |
| --- | --- | --- |
| `NSMBU_SCREENSHOT_GAMEPAD` | Screenshot the GamePad | Includes the GamePad window in framed screenshots. *(Settings has this control. Debug does not list it)* |
| `NSMBU_DUMP_PRESENT` | Dump the presented picture | Writes each presented TV picture to disk for visual compare runs. |

## Shaders

Shader compile, logging, and render-thread behavior. Several log flags duplicate Settings → Debug → Logs.

| Variable | Debug label | Effect |
| --- | --- | --- |
| `NSMBU_SYNC_GPU` | Sync the GPU | Waits for the GPU after graphics work (Metal; slows the game, helps catch races). |
| `NSMBU_SYNC_SHADERS` | Sync shader compiles | Compiles shaders on the calling thread instead of in the background. |
| `NSMBU_SYNC_STATS` | Sync stats | Prints frame sync statistics from the GX2 thread. |
| `NSMBU_COPYDBG` | Log graphics copies | Logs graphics memory copies and surface updates to nsmbu.log. |
| `NSMBU_NO_RT_MIPS` | No render-target mipmaps | Does not generate mipmaps for render-target textures. On Mali this is the default; set NSMBU_NO_RT_MIPS=0 to force them on. |
| `NSMBU_MTL_SHADER_KEY_VERIFY` | Verify Metal shader keys | On Metal, recomputes the wide shader key on every lookup and asserts it matches. |
| `NSMBU_MTL_WIDE_SHADER_KEYS` | Wide Metal shader keys | On Metal, uses wider shader lookup keys (compatibility testing). |
| `NSMBU_SHADER_WARM` | Warm shaders | Shader warm pass: hidden windows, no audio, records pipelines for setup (do not set by hand unless you know the warm flow). |
| `NSMBU_NO_CHUNK` | No shader chunks | Disables chunked shader compilation. |
| `NSMBU_NO_UV_SNAP` | No UV snap | Disables UV snap rounding in the shader translator. |
| `NSMBU_SNAPSHOT` | Snapshot shaders | Records shader bytecode snapshots for later replay. |
| `NSMBU_DUMP_SHADERS` | Dump shaders | Writes translated shader sources to disk when pipelines build. |
| `NSMBU_LOG_INVALIDATE` | Log invalidation | Logs texture and surface invalidation to nsmbu.log. Covered by Settings → Debug → Logs → Graphics. |
| `NSMBU_LOG_RESCALE` | Log rescale | Logs internal resolution rescale events to nsmbu.log. Covered by Settings → Debug → Logs → Graphics. |
| `NSMBU_LOG_TEXCHECK` | Log texture checks | Logs texture consistency checks to nsmbu.log. Covered by Settings → Debug → Logs → Graphics. |
| `NSMBU_LOG_TITLE` | Log the window title | Logs window title changes to nsmbu.log. |
| `NSMBU_LOG_VSYNC` | Log vsync | Logs vsync and present pacing to nsmbu.log. Covered by Settings → Debug → Logs → Stalls. |
| `NSMBU_LOG_LONGWAIT` | Log long waits | Logs long thread waits to nsmbu.log. Covered by Settings → Debug → Logs → Stalls. |
| `NSMBU_NO_RENDER_THREAD` | No render thread | Runs GX2 render work on the game thread instead of a dedicated render thread. |
| `NSMBU_DECODE_CHECK` | Check texture decode | Verifies guest texture decode against the host path (slow; catches decode bugs). |
| `NSMBU_UPLOAD_PROFILE` | Profile uploads | Logs GPU upload timing breakdowns. |

## Vulkan

Vulkan-only behavior, stats, and CPU-path optimizations (see [vulkan.md](vulkan.md)).

| Variable | Debug label | Effect |
| --- | --- | --- |
| `NSMBU_VK_BC_TIMING` | Time BC decode | Times BC texture decode and logs slow decodes. |
| `NSMBU_VK_BC_VERIFY` | Verify BC decode | Compares BC decode results against a reference path. |
| `NSMBU_VK_BUFFER_CACHE_LOG` | Log the buffer cache | Logs buffer-cache hits, misses, and evictions. |
| `NSMBU_VK_BUFFER_CACHE_VERIFY` | Verify the buffer cache | Keeps a CPU copy of cached uploads and compares on every hit (slow; correctness aid). See [vulkan.md](vulkan.md). |
| `NSMBU_VK_CPU_ONLY_STATS` | CPU-only stats | Vulkan stats without GPU timestamps (pairs with NSMBU_VK_STATS). See [vulkan.md](vulkan.md). |
| `NSMBU_VK_DESCRIPTOR_RANKS` | Rank descriptors | Pre-sorts descriptor writes by binding rank. Default on when unset on desktop; Debug off saves `0`. See [vulkan.md](vulkan.md#cpu-paths-on-by-default-since-2026-10-07-formerly-opt-in-cpu-experiments). *(Vulkan CPU path; on by default when unset)* |
| `NSMBU_VK_FEEDBACK_ALLOC_LOG` | Log feedback allocation | Logs feedback image allocations in the Vulkan backend. |
| `NSMBU_VK_FEEDBACK_STATS` | Feedback stats | Logs feedback copy statistics each frame batch. |
| `NSMBU_VK_FETCH_MEMO` | Remember fetch shaders | Reuses fetch-shader lookups within a frame after re-validation. Default on when unset; Debug off saves `0`. See [vulkan.md](vulkan.md#cpu-paths-on-by-default-since-2026-10-07-formerly-opt-in-cpu-experiments). *(Vulkan CPU path; on by default when unset)* |
| `NSMBU_VK_FORCE_BC_DECODE` | Force BC decode | Always decodes BC textures on the CPU even when the GPU could load them natively. |
| `NSMBU_VK_FORCE_DEPTH_CLAMP_EMULATION` | Force depth clamp emulation | Forces depth-clamp emulation instead of the native Vulkan path. |
| `NSMBU_VK_FORCE_INIT_FAIL` | Force Vulkan init to fail | Forces Vulkan initialization to fail so the game exercises the Metal fallback (can quit). *(can quit or crash)* |
| `NSMBU_VK_GPU_PASS_TIMESTAMPS` | GPU pass timestamps | Writes GPU timestamp queries per render pass. |
| `NSMBU_VK_GPU_TIMESTAMPS` | GPU timestamps | Writes GPU timestamp queries around draws (pairs with NSMBU_VK_STATS). |
| `NSMBU_VK_PIPELINE_LOOKASIDE` | Pipeline lookaside | Small exact-match pipeline cache in front of the map lookup. Default on when unset; Debug off saves `0`. *(Vulkan CPU path; on by default when unset)* |
| `NSMBU_VK_REUSE_FEEDBACK_IMAGES` | Reuse feedback images | Retains compatible feedback-copy images across draws. Default on when unset; Debug off saves `0`. *(Vulkan CPU path; on by default when unset)* |
| `NSMBU_VK_REUSE_UNIFORM_SNAPSHOTS` | Reuse uniform snapshots | Reuses immutable uniform GPU slices after a full byte compare. Default on when unset; Debug off saves `0`. *(Vulkan CPU path; on by default when unset)* |
| `NSMBU_VK_REUSE_VERTEX_SNAPSHOTS` | Reuse vertex snapshots | Reuses vertex GPU slices after a full guest-byte compare. Default on when unset; Debug off saves `0`. *(Vulkan CPU path; on by default when unset)* |
| `NSMBU_VK_SAMPLER_MEMO` | Remember samplers | Reuses the last matching Vulkan sampler handle. Default on when unset; set `0` to disable. *(Vulkan CPU path; on by default when unset)* |
| `NSMBU_VK_SHADER_ADDRESS_MEMO` | Remember shader addresses | Avoids bumping the shader key when only texture address words 2/3 change. Default on when unset; Debug off saves `0`. *(Vulkan CPU path; on by default when unset)* |
| `NSMBU_VK_SHADER_KEY_DIRTY` | Mark shader keys dirty | Narrows shader-key invalidation to registers that affect the current Vulkan key. Default on when unset; Debug off saves `0`. *(Vulkan CPU path; on by default when unset)* |
| `NSMBU_VK_SHADER_STATE_MEMO` | Remember shader state | Caches gathered shader linkage keys per stage. Default on when unset; Debug off saves `0`. *(Vulkan CPU path; on by default when unset)* |
| `NSMBU_VK_SKIP_REDUNDANT_BINDS` | Skip redundant binds | Skips back-to-back identical descriptor set binds. Default on when unset; Debug off saves `0`. *(Vulkan CPU path; on by default when unset)* |
| `NSMBU_VK_SKIP_VERTEX_BINDS` | Skip vertex binds | Skips redundant vertex buffer binds after snapshot prep. Default on when unset; Debug off saves `0`. *(Vulkan CPU path; on by default when unset)* |
| `NSMBU_VK_SPARSE_HASH_MEMO` | Remember sparse hashes | Reuses sparse texture sample hashes when page tracking is unavailable. Default on when unset; Debug off saves `0`. *(Vulkan CPU path; on by default when unset)* |
| `NSMBU_VK_SPECIALIZE_INDICES` | Specialize index shaders | Uses a typed index reader for eligible draws. Default on when unset; Debug off saves `0`. *(Vulkan CPU path; on by default when unset)* |
| `NSMBU_VK_STATS` | Vulkan stats | Every 120 frames, logs Vulkan frame rate, upload stats, and batching counts. Covered in part by Settings → Debug → Logs → Performance. |
| `NSMBU_VK_SYNC_NEGATIVE_CONTROL` | Sync negative control | Forces an extra GPU sync on the negative-control path (A/B testing). |
| `NSMBU_VK_UNCAPPED` | Vulkan fast forward | Vulkan present loop without frame pacing (developer fast-forward; distinct from NSMBU_UNCAPPED). |
| `NSMBU_VK_VALIDATION` | Vulkan validation | Enables the Vulkan validation layer when installed. See [vulkan.md](vulkan.md). |
| `NSMBU_VK_VERTEX_COPY_WINDOW` | Vertex copy window | Uses a sliding guest window for vertex uploads (experimental vertex path). |
| `NSMBU_VK_VERTEX_HISTORY_PROBE` | Probe vertex history | Logs when vertex history reuse is considered but rejected. |
| `NSMBU_VK_VERTEX_HISTORY_REUSE` | Reuse vertex history | Second vertex snapshot slot per binding; needs NSMBU_VK_REUSE_VERTEX_SNAPSHOTS. Default on when unset; Debug off saves `0`. *(Vulkan CPU path; on by default when unset)* |
| `NSMBU_VK_VERTEX_WINDOW_STATS` | Vertex window stats | Logs vertex window hit and miss rates. |

## Traces

Guest tracing, watches, and scheduler probes.

| Variable | Debug label | Effect |
| --- | --- | --- |
| `NSMBU_TRACE_FUNCS` | Trace functions | Traces guest function entry and exit for addresses listed in NSMBU_TRACE_FUNCS value vars. |
| `NSMBU_TRACE_MSG` | Trace messages | Logs OS message dispatch on the game thread. |
| `NSMBU_NAN_PROBE` | NaN probe | Traces guest floating-point when a result is NaN. |
| `NSMBU_TICK_STATS` | Tick stats | Logs scheduler tick statistics from the thread pool. |
| `NSMBU_RTL_TRACE` | Trace right-to-left text | Logs right-to-left text layout hook events (language debugging). |

## Tests

Automation hooks (`NSMBU_TEST_*`). Hidden on Settings → Debug until you turn on **Show automation variables**.

| Variable | Debug label | Effect |
| --- | --- | --- |
| `NSMBU_TEST_CEMU_TRACE` | Cemu trace | Logs Cemu-style pack reads during automated tests. |
| `NSMBU_TEST_CONTENT_TRACE` | Trace content reads | Logs mod content file reads during automated tests. |
| `NSMBU_TEST_DEBUG` | Test debug | Enables extra `[test]` logging for harness-driven runs. |
| `NSMBU_TEST_FIXED_SEED` | Fixed test seed | Resets scripted input timelines from the align TV frame (see [Compare two scripted runs](automation.md#compare-two-scripted-runs)). |
| `NSMBU_TEST_HOST_CRASH` | Crash in the host | Crashes the host deliberately after startup (automation only; can quit). *(can quit or crash)* |
| `NSMBU_TEST_TRIM` | Force full memory trims | Forces a full memory trim every frame so automation can exercise the Android low-memory path (see [issue137_trim.py](../../tools/scripting/probes/issue137/issue137_trim.py)). |

## Regenerating this file

```bash
python3 tools/doc/env_flags_doc.py
```
