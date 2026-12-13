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
Settings → Debug lists each row tagged `debug` in this header (and optional automation rows).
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
Value variables (paths, numbers, timelines) are named in `env.h` and described in the pages that use them ([automation.md](automation.md), [vulkan.md](vulkan.md), [framerate.md](framerate.md), and the pages under [features/](../features/)).
This file is how a variable is defined in code and how the Debug tab saves it.

The host test `env` covers `.name()`, a read after `setenv`, and `env::unset`.
It fails when a flag has an empty label.
It fails when `runtime/src` passes an `NSMBU_` name to `getenv`.
`env.cpp` is the file that may call `getenv` for a catalog name.

## Debug tab

Settings → Debug lists a short **Advanced** set tagged `debug` in `env.h`, plus optional automation rows.
A flag is a checkbox.
A checked flag sets the variable to `1`.
A cleared flag removes the variable.
A cleared CPU-path flag saves `0`.
`default_vulkan_cpu_paths` writes `1` only when that variable is unset.
A value is a text field when it appears in the Advanced list (automation values only today).
An empty value removes the variable.
The variable name is under the control.
A text filter matches the label or the variable name.
The Tests group holds every `NSMBU_TEST_` row.
It stays hidden until you turn on **Show automation variables**, or you filter by a test name.

Logs, World map, and the collision viewer stay on this tab.
The five log boxes leave the `NSMBU_LOG_*` variables unset.
A row tagged `placed` already has a Settings control elsewhere.
`env::apply_saved` still applies any `dbg.*` line in `settings.ini` for catalog names except `placed` rows, even when Debug does not list that row.
The Settings control owns a `placed` choice.
A name set in the shell still overrides the control for that start.
`NSMBU_COLLISION_VIEWER` is placed.
The collision box on this tab covers it.
When `NSMBU_COLLISION_VIEWER` is set, that box stays locked.
`NSMBU_FXAA` is placed.
Graphics → Edge smoothing covers it.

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

Present-cap variables and pose checks are in [Frame rate](framerate.md#interpolation-variables).

## Scripted compare runs

`NSMBU_TEST_STATUS_TRACE`, `NSMBU_TEST_ALIGN_SCENE`, and `NSMBU_TEST_FIXED_SEED` are in [Compare two scripted runs](automation.md#compare-two-scripted-runs).
