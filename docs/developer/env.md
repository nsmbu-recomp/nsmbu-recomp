# Runtime environment variables

`runtime/src/core/env.h` is the list of `NSMBU_*` names the runtime reads.
Each name is one row in that header.
The row is an inline `env::Var`.
A flag row has a Debug label.
A value row has an empty label.
`runtime/src/core/env.cpp` implements `env::set`, `env::unset`, and `env::apply_saved`.

A read is a call on the object.
`env::NO_HOST_INPUT()` returns the same pointer `getenv` returns.
`env::NO_HOST_INPUT.name()` is the string `"NSMBU_NO_HOST_INPUT"` when a log or a `setenv` needs it.
`integer_or`, `real_or`, `u64_or`, and `ul_or` return the parsed number, or the fallback when the variable is unset.
`enabled` is true when the value is set and `atoi` is not `0`.
`present` is true when the variable is set.

The C++ name is the environment name without `NSMBU_`.
`NSMBU_VK_DRAW_BATCH` is `env::VK_DRAW_BATCH`.

Add an `NSMBU_*` name only as a row in `runtime/src/core/env.h`.
Give a flag a Debug label.
Read the name through `env::Var`.
Settings → Debug lists each row.
The [Debug tab](#debug-tab) section says how the game saves a choice.

`env::set` writes a catalog name and overwrites the current value.
A call site can still call `setenv` with `.name()` (`_putenv_s` on Windows).
`setenv(env::STATE_DIR.name(), path, 0)` is that form.
`env::unset(env::RENDERER_RUNTIME)` clears a catalog name on every platform.

Host names stay on `getenv`: `HOME`, `APPDATA`, `USER`, `USERNAME`, `USERPROFILE`, and `XDG_CONFIG_HOME`.
The MoltenVK settings `MVK_CONFIG_USE_METAL_ARGUMENT_BUFFERS` and `MVK_CONFIG_PREFILL_METAL_COMMAND_BUFFERS` stay on `setenv` in the Vulkan backend.
Those names are not in `runtime/src/core/env.h`.

On Android, `env.txt` lines are file data applied with `setenv`.
They are not a second list of variable names.

Every **flag** has a one-line effect in [env-flags.md](env-flags.md).
Value variables (paths, numbers, timelines) are named in `env.h` and described in the feature docs that use them ([automation.md](automation.md), [vulkan.md](vulkan.md), the pages under [features/](../features/), and install notes under [user/](../user/)).
This file is how a variable is defined in code and how the Debug tab saves it.

The host test `env` covers `.name()`, a read after `setenv`, and `env::unset`.
It fails when a flag has an empty label.
It fails when `runtime/src` passes an `NSMBU_` name to `getenv`.
`env.cpp` is the file that may call `getenv` for a catalog name.

## Debug tab

Settings → Debug lists every row.
A flag is a checkbox.
A checked flag sets the variable to `1`.
A cleared flag removes the variable.
A cleared CPU-path flag saves `0`.
`default_vulkan_cpu_paths` writes `1` only when that variable is unset.
A value is a text field.
An empty value removes the variable.
The variable name is under the control.
A text filter matches the label or the variable name.
The Tests group holds every `NSMBU_TEST_` row.
It stays hidden until you turn on **Show automation variables**, or you filter by a test name.

Logs, World map, and the collision viewer stay on this tab.
The five log boxes leave the `NSMBU_LOG_*` variables unset.
`NSMBU_COLLISION_VIEWER` is tagged `placed`.
The list skips a placed row.
The collision box covers that variable.
When `NSMBU_COLLISION_VIEWER` is set, that box stays locked.

A name that is set at launch stays locked for that start.
The saved key is `dbg.` plus the variable name.
The file is `settings.ini` in the config directory.
`NSMBU_SETTINGS` selects that file.
When `NSMBU_NO_HOST_INPUT` is set, the game skips the file.

`main` applies saved choices in this order:

1. `apply_portable_mode`.
2. The platform sets the config directory.
3. `env::apply_saved`, with overwrite 0.
4. The `NSMBU_SHADER_WARM` check that calls `setvbuf`.
5. `default_vulkan_cpu_paths`.
6. `apply_env_txt` on Android and iOS.

On Android, step 2 sets `XDG_CONFIG_HOME`.
On iOS, step 2 changes to the Documents directory.
`apply_env_txt` overwrites a saved Debug choice.

Restart the game after a change.
A function-local `static const` keeps the first read.

These rows show "This can quit or crash the game."

- `NSMBU_TEST_CRASH_AT`
- `NSMBU_TEST_HOST_CRASH`
- `NSMBU_VK_FORCE_INIT_FAIL`
- `NSMBU_EXIT_AT_FRAME`

`HOME`, `USERPROFILE`, and `CANNON_RAW` stay outside the catalog.
`env::expand_path` reads `HOME` and `USERPROFILE`.
The `cpu` tag builds `vulkan_cpu_paths`.
That array has 15 entries.

## Frame interpolation

Course models blend between the last two logic poses when in-between frames are on.
A picture's pose is the uniform block copied when its display list runs.
Snapshot that block at submit, as `vendor/ZeldaWWHDRecomp/runtime/src/gx2/submitted_uniforms.h` does.
`vendor/decomp/docs/frame-loop.md` is the order of `ModelG3d::calc`, `calcGPU`, and the render-thread copy.
`interp_picture_test` checks that a later write to the live block leaves the copied pose unchanged.
A pose or camera change is done when that test passes and two consecutive TV frames are dumped with `NSMBU_DUMP_FRAMES`.
`NSMBU_INTERP_MODEL_TRACE` is how many moving course pictures to log.
Each `[interp] pose` line has the hold flag, the blend weight, and the previous, current, and drawn bone translations.
`nsmbu test pose-direction-120` walks in `1-1` at 120 fps and checks that drawn point stays on the segment between the two logic poses.
Each player's head is a one-bone model with no skeleton uniform, and that test also checks the uploaded shape matrix.
The model view-projection is rebuilt from that same halfway camera.
Course tiles read the live ortho instead, so that split and the tile-only sample are in [framerate.md](framerate.md).
A hold does not run `calcGPU`, so the uniform would otherwise keep the full camera step.
The dump steps are in `docs/developer/automation.md`.
`NSMBU_INTERP_FPS` is a present cap.
30, 60, 120, 144, 165, and 240 are the listed rates.
Any other value from 60 to 1000 is a custom cap.
A value below 60 other than the 30 preset is 60.
Guest logic stays at 60 steps/s.
The 30 fps preset runs two logic steps per picture.
`NSMBU_UNCAPPED=1` starts in Fast forward: one game step per picture and no frame limit.
`NSMBU_INTERP=0` forces interpolation off for that start.
`NSMBU_INTERP=1` forces it on.
When `NSMBU_INTERP` is unset, in-between frames above 60 fps are on.
Off keeps one picture per game step and paces those pictures at 60 fps.
The 30 fps preset still runs two logic steps per picture.
Other interpolation variables (`NSMBU_INTERP_PACED`, and the rest in `env.h`) are listed only in `env.h` unless a feature doc describes them.

## Scripted compare runs

These variables are used by `nsmbu scenario` and `nsmbu compare-runs` (see `docs/developer/automation.md`).

- `NSMBU_TEST_STATUS_TRACE=path` appends one line per logic step: step, scene, map, course, pack, and player x, y, z.
- `NSMBU_TEST_ALIGN_SCENE=name` names the scene (`Title`, `Map`, `CourseTask`, ...) whose first logic step is the align point.
  The runtime logs `[test] align at logic step N scene=NAME` there and records the TV frame.
- `NSMBU_TEST_FIXED_SEED=1` counts `NSMBU_PRESS`, `NSMBU_KEYS`, `NSMBU_STICK`, `NSMBU_RSTICK`, and `NSMBU_DUMP_FRAMES` from that TV frame, which counts as frame 1800.
  It writes no guest memory.
  `NSMBU_EXIT_AT_FRAME` stays on raw TV frames.
