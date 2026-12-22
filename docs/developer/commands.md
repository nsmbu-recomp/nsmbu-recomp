# Native executable

There is no TypeScript CLI and no `nsmbu` executable on `PATH`.
The game binary is the debug or release executable under `build/`.
One-shot live control is `python3 tools/cli/nsmbu_agent.py -s NAME`.
`just install-agent` writes `nsmbu-agent` to `~/.local/bin`.
A multi-step live check is a Python file that imports `nsmbu`.
That library lives in `tools/cli/nsmbu` and the CLI uses the same calls.
Keep `tools/scripting/` for golden repros and e2e checks.
Put a one-off or variation in a scratch file.
`nsmbu-agent py -s NAME FILE` runs it on that game.
`py` requires the session name.
The same `-s` on the next script uses that process.
The file calls the bound `nsmbu` API.
`nsmbu-agent py -s NAME checks/close.py` quits that game.
`nsmbu-agent -s NAME session stop` is the same quit.

## Build and launch

`just` runs the common commands.
`just` with no arguments lists them by group (build, run, game, check, dev).

```bash
just run
just launch
just launch -- --open 1-1
just launch -- --open 1-2 --save 2
just replay 1-1
just replay 1-1 --uncapped
just record door 1-1
```

`just decomp` starts `build/decomp-debug/nsmbu`.
`python3 tools/run/launch.py --decomp` is the same command.
`nsmbu.open()` starts a muted debug game in the background.

Headless exit-at-frame boots use `tools/scripting/helpers/headless_boot.py` (see [Headless boot](#headless-boot)).

The same scripts:

```bash
python3 tools/build/build.py
python3 tools/run/launch.py
python3 tools/run/launch.py -- --open 1-1
python3 tools/run/launch.py -- --open 1-2 --save 2
NSMBU_NO_AUDIO=1 python3 tools/run/launch.py -- --open 1-1
```

`--save` picks Mario save file 1, 2, or 3 for that boot.
`--open` accepts only a pack token such as `1-1`, not a `:2` suffix.

`tools/run/launch.py` sets `NSMBU_PROFILE`, `NSMBU_VK_STATS`, and `NSMBU_SYNC_STATS` when those variables are unset.
Those three variables turn on the Performance logs.
`just run` passes `--no-debug-env`, so a normal run does not set them.
`--no-debug` and `--no-debug-env` both leave them unset.
`--no-debug` also prefers the release executable.
Extra arguments after `--` go to the executable.

A warm build, same compilers and flags, can run `cmake --build build/debug` only.
`tools/build/build.py` runs `cmake -S` first.

## Live game

The script guide is `.cursor/skills/scripting/SKILL.md`.
The one-shot CLI guide is `.cursor/skills/nsmbu-agent/SKILL.md`.
`nsmbu.open()` starts one muted debug game in the background.
It copies `game/scripting-save/` into that session's save first.
The game writes `nsmbu/sessions/` and leaves `game/scripting-save/` alone.
`nsmbu.close()` quits it.
A debug build listens on `127.0.0.1`.
The log line `[scripting]` names the URL.
With the listener up, `nsmbu.log` also gets `[status]` lines when scene, pack, map/course, overlay, or menu focus change (`NSMBU_STATUS_LOG=1` forces the same without a listener).
Filter with `nsmbu-agent -s NAME log get --tag status`.
The listener is not built for Windows.

## Settings without the overlay

Prefer `nsmbu.setting` / `nsmbu.settings` when a script only needs to change a saved option.
Those calls write the session `settings.ini` key and apply live cheat toggles.
They do not open Settings.

```python
import nsmbu

nsmbu.settings(cheatsEnabled=True, infiniteTime=True, superStar=False, noclip=False)
nsmbu.setting("noclip", True)
```

Keys match the `settings.ini` names (`cheatsEnabled`, `noclip`, `superStar`, `infiniteTime`, and the rest).
Bools become `"1"` or `"0"`.
`nsmbu.setting("resScale", 2)` changes the live internal resolution.
`nsmbu.boot_settings(**keys)` merges keys into that file before `nsmbu.open`.
Use it when a key must be in the file before launch, such as `drcMode`.
`nsmbu.clear_boot_cheats()` writes `noclip=0` and `superStar=0` before the next launch.
`nsmbu.fly_cheats()` turns on cheats, Noclip, and Infinite time after Mario is standing.

## Settings overlay

Open Settings only when the script must click a control that has no `setting` key, such as a one-shot cheat button.
`nsmbu.overlay()` returns the open state, the tab id, and one row for each control in the last drawn frame.
Each row has `name`, `id`, the normalized rect, and `checked` when the control is a toggle.
The rect is relative to the TV window, from 0 to 1.
`nsmbu.overlay_open(tab)` opens Settings and selects a tab such as `cheats`.
`nsmbu.overlay_close()` closes Settings.
`nsmbu.overlay_click(name)` clicks a control by its visible name.
It resolves the name against the last drawn frame and retries while the overlay draws.
`nsmbu.overlay_click(x=..., y=...)` clicks a point in the TV window.
The click holds the left button one frame, then releases it.

```python
import nsmbu

nsmbu.overlay_open("cheats")
nsmbu.overlay_click("Yoshi by player 1")
print(nsmbu.overlay())
nsmbu.overlay_close()
```

The overlay must be open before a click.
A control that is disabled, such as a cheat button while cheats are off, ignores the click.

## Map exit scripts

Two scripts compare a quit after you enter course `1-2` from the map with a quit after `--open 1-2`.

```bash
nsmbu-agent py -s exitmatch checks/map_exit_walk.py
nsmbu-agent py -s exitmatch checks/map_exit_open.py
```

Run the walk script first.
Wait until that game is closed.
Then run the open script.
A second `nsmbu.open()` in the same script can fail while the first process still holds the listen port.

`nsmbu.status()` includes `node_name`, `map_lock`, `map_x`, and `node_x`.
`nsmbu.wait_map` waits until the overworld reports a node name.
File reads use the builtin `open`.

The 100% save starts on node `W1M0` at map x `-5440`.
A stick held for 90 frames walks past `W102` and stops on `W1K1`.
The walk script uses short steps and pauses when map x is near `-4960`.
That pause selects node `W102`, which is pack `1-2`.
Press A twice.
The course can be up while `scene` is still `Map`.
Both scripts quit from the pause menu.
Plus opens it once.
Continue is the top button.
The stick moves the cursor onto Quit.
A opens the map prompt.
That prompt starts on Cancel.
Right selects OK, then A.
`nsmbu.leave()` is a course-out request.
It skips that menu, so it is not this quit.
`nsmbu.reload_pack()` asks the guest leave-and-enter sequencer to leave the live course and re-enter the same pack (Phase 1 level hot reload).
`nsmbu.soft_reload()` does the same re-enter, then teleports Mario back to the pre-reload pose (Phase 2a).
`nsmbu.soft_reload(inplace=True)` keeps `CourseTask`, rebinds the live course archive from `course_res_pack/<pack>.szs`, reloads changed tileset and actor archives, tears down non-player actors, rebuilds Bg tables, and re-enters MapActors (Phase 2b).
Smoke: `nsmbu-agent py -s reload reload/reload_smoke.py`.
A changed pack is `checks/level_mod_reload_inplace.py`.
Wait until the map has a node name, then wait 90 more frames before the screenshot.
The first named frame can be black.

Pictures and `result.json` go under the temp directory `nsmbu-recomp/exit-match/`.
The 2026-12-12 quit is in [Native boot skip](../modding/intro-skip.md#map-return-after-directed-open).

## Replay

`just replay 1-1` plays the checked-in pad timeline in [tools/scripting/replays/](../../tools/scripting/replays/).
Launch materializes a temp `.replay` text file.
It sets `NSMBU_REPLAY_INPUT` and opens the `course=` pack.
`--uncapped` sets `NSMBU_UNCAPPED=1`.
That run takes one game step per picture and drops the frame cap.
Pass a path to play an ad-hoc `.replay` file instead of a catalog name.
Other words go to `tools/run/launch.py`, as in `just replay 1-1 -- --trace`.
A file with no `course=` line needs a course token such as `1-1`.

`nsmbu-agent py -s ground checks/ground_shift.py` captures the 1-1 camera unlock at 120 fps.
It plays the 1-1 timeline and prints the yellow-block deltas from that unlock.
The steady camera step is in [Frame rate](framerate.md#measured-ground-step).

## Record

`just record NAME` starts the debug game and writes pad input to `.tmp/replay/NAME.replay`.
`just record door 1-1` opens course `1-1` and stores that name in the file's `course=` line.
`just record 1-1` writes `.tmp/replay/1-1.replay` and opens course `1-1`.
The game replaces that file when the course starts.
A path that contains a directory writes that path.
Other words go to `tools/run/launch.py`, as in `just record door 1-1 -- --trace`.
`just replay NAME` plays a catalog timeline or an ad-hoc file.

## Headless boot

`python3 tools/scripting/helpers/headless_boot.py NAME` runs one hidden boot.
Set `NSMBU_EXIT_AT_FRAME` or the script refuses.
`NSMBU_PRESS` and `NSMBU_STICK` are the pad timeline.
A custom check is its own Python file that imports `nsmbu` (live checks use `nsmbu.open()` and `nsmbu-agent py -s NAME FILE`; see the scripting skill).
Keep a lasting repro or e2e check under `tools/scripting/`.
One-shot live commands use `python3 tools/cli/nsmbu_agent.py`, or `nsmbu-agent` after `just install-agent`.
Course pad timelines live in `tools/scripting/replays/`.
`just replay 1-1` plays one of those.

## Decomp compare

`python3 tools/run/decomp_compare.py` starts the recompiled game and the decomp build together.
Both boots are hidden.
The tool logs each status difference while both boots run.
Set `NSMBU_EXIT_AT_FRAME` or pass `--exit-frame`.
The harness check is in [Decompile one function](decomp.md#check).

## Shader course list

Refresh `tools/shadercache/courses.nsht` with [Refresh the shader course list](shader-tour.md).
The script is `tools/scripting/checks/shader_tour.py`.
The session name is `shadertour`.

## Other Python tools

- `recomp/analyze.py` — branch islands in recomp output
- `tools/rpx/ppcdis.py` — disassemble guest `.text`
- `tools/frames/flicker.py` — compare frame dumps
- `tools/bench/bench_lib.py` — save-state A/B statistics
- `tools/shader/shaderprep.py` — Metal head start (`template`, `build`) and Vulkan course template (`vtemplate`, `vbuild`)

Host tests are CTest targets.

```bash
ctest --test-dir build/debug --output-on-failure
```
