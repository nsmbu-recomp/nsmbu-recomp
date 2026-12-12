# Debug tab for every environment variable

Settings → Debug lists every `NSMBU_*` variable in `runtime/src/core/env.h`.
A flag is a checkbox that sets the variable to `1`.
A value is a text field.
The shell value at launch wins.
That control stays locked.
A saved choice applies at the next start.

The row list in `env.h` is the source of that tab.
A new variable has to be a row in that list.

## The tab today

`tab_debug` in `runtime/src/overlay/overlay.cpp` draws three blocks.
Logs has five boxes: Performance, Graphics, Input, Audio, and Stalls.
World map has the start-menu Settings box.
Course debug has the collision viewer.
`NSMBU_COLLISION_VIEWER` locks that box when the variable is set.
The other variables have no control on this tab.

## The catalog today

The `ENV` macro in `runtime/src/core/env.h` defines 279 variables.
`runtime/src/core/env.cpp` implements `unset`, `expand_path`, and `vulkan_cpu_paths`.
`vulkan_cpu_paths` has 15 entries.
`default_vulkan_cpu_paths` in `runtime/src/main.cpp` sets each one to `1` when it is unset.
At least 45 call sites store a read in a function-local `static const bool`.
That copy stays until the process starts again.

Three files still pass an `NSMBU_` string to `getenv`.
The files are `runtime/src/gfx/vulkan/present_trim.cpp`, `runtime/src/gfx/vulkan/batch_draw_part2.h`, and `runtime/test/script_frame_test.cpp`.
`batch_draw_part2.h` reads `NSMBU_TEST_BATCH_CHUNK`.
That name is missing from `env.h`.

`env::expand_path` reads `HOME` and `USERPROFILE`.
Those host names stay out of the catalog.
`CANNON_RAW` in `runtime/src/hooks/cs_probe.cpp` stays a local probe.
`main` reads `NSMBU_SHADER_WARM` before `apply_portable_mode`.
Android sets `XDG_CONFIG_HOME` after `default_vulkan_cpu_paths`.
`apply_env_txt` on Android and iOS then calls `setenv` with overwrite 1.

## The row list

Replace `ENV` with one row list in `env.h`.
`env.cpp` builds the catalog array from that same list.
The macro emits the object and the catalog entry together.
`tab_debug` walks the array.
`env_test` fails when a flag has an empty label.
`env_test` fails when `runtime/src` passes an `NSMBU_` string to `getenv`.
`env.cpp` is the file that calls `getenv` for a catalog name.

Each row has a kind, a group, and a label.
The kind is flag or value.
A flag needs a label.
A value has an empty label.
Use these groups:

- Session
- Display
- Input
- Audio
- Interpolation
- Saves
- Capture
- Shaders
- Vulkan
- Traces
- Tests

Unset is off for a flag.
`1` is on for a flag.
Read the call sites before you pick the kind.
A path, a frame number, or a script string is a value.
`NSMBU_PERF_HINT` and `NSMBU_FAST_CORES` are values.
Unset means on for those two.

A `NO_` name stays a flag.
A checked flag sets the variable to `1`.
A cleared flag removes the variable.

Tag `NSMBU_COLLISION_VIEWER` as `placed`.
The generated list skips a `placed` row.
The collision box on this tab already covers it.
The five log boxes stay.
Those boxes leave the `NSMBU_LOG_*` variables unset.
Those rows stay in the list.

Tag the 15 CPU-path rows.
Build `vulkan_cpu_paths` from that tag.

## What the tab draws

Keep Logs, World map, and the collision viewer.
Draw the other rows under one heading per group.
Show the variable name under the control.
A text filter matches the label or the variable name.
The Tests group starts closed.
That group holds every `NSMBU_TEST_` row.

A row that quits or crashes the process uses one help line.
The line is "This can quit or crash the game."
`NSMBU_TEST_CRASH_AT`, `NSMBU_TEST_HOST_CRASH`, `NSMBU_VK_FORCE_INIT_FAIL`, and `NSMBU_EXIT_AT_FRAME` use that line.

Desktop and Android both call `tab_debug`.
There is one list.

## When a change applies

Add `env::set` beside `env::unset`.
Use `setenv`, and `_putenv_s` on Windows.
A checked box calls `env::set` with `1`.
A cleared box calls `env::unset`.
A value field calls `env::set` with the field text.
An empty value field calls `env::unset`.

Save the choice in `settings.ini`.
The key is `dbg.` plus the variable name.
The file is `host::config_dir()` plus `/settings.ini`.
`overlay_sdl.cpp` already builds that path.

A cleared CPU-path flag saves `0`.
`apply_saved` writes that `0` before `default_vulkan_cpu_paths`.
That default writes `1` only when the variable is unset.
Every other cleared flag removes the key.
The next start leaves that variable unset.

Call `env::apply_saved` from `main` with overwrite 0.
A shell value stays in place.
Use this order:

1. `apply_portable_mode`.
2. The platform sets its config directory.
3. `env::apply_saved`.
4. The `NSMBU_SHADER_WARM` `setvbuf` check.
5. `default_vulkan_cpu_paths`.
6. `apply_env_txt` on Android and iOS.

On Android, step 2 is the `XDG_CONFIG_HOME` assignment.
On iOS, step 2 is the Documents directory change.
`apply_env_txt` still overwrites the saved Debug choice.
Move `default_vulkan_cpu_paths` down to step 5.
Nothing between the old call and step 5 reads those 15 variables.

The tab says to restart the game.
A function-local `static const` keeps the first read.
Those 45 copies stay for this work.

## The rule

Add these sentences under Rules in `AGENTS.md`:

> Add an `NSMBU_*` name only as a row in `runtime/src/core/env.h`. Give a flag a Debug label. Read the name through `env::Var`.

Update the "To add a variable" steps in `docs/developer/env.md` to the same rule.
The catalog is the check.
A row with no Debug label fails `env_test` when the kind is flag.
A direct `getenv` of an `NSMBU_` name under `runtime/src` fails `env_test`.

## Changelog

Add one line under `## [Unreleased]` when the tab ships.
Use this line:

> Settings → Debug lists each environment switch. Turn one on there, then restart the game.

## Work order

1. Replace the `ENV` macro with the row list. Keep each `env::NAME` call.
2. Classify each row from its call sites.
3. Build `vulkan_cpu_paths` from the CPU-path tag.
4. Add `env::set` and `env::apply_saved`.
5. Call `apply_saved` in `main` before `default_vulkan_cpu_paths`.
6. Draw the catalog from `tab_debug`.
7. Read `NSMBU_VK_PRESENT_TRIM` and `NSMBU_VK_BATCH_RUNS` through `env::Var`.
8. Add the `NSMBU_TEST_BATCH_CHUNK` row.
9. Add the `AGENTS.md` rule, and update `docs/developer/env.md`.
10. Extend `env_test`. Build the `env_test` target. Run it.
11. Add the Unreleased changelog line.
