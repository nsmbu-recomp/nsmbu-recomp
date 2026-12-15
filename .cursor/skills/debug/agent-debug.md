# Check a change

Pick the smallest loop that can fail the change.
A loop is small when it can fail this change and it skips every larger check.
The steps are the `debug` skill (`.cursor/skills/debug/SKILL.md`).
This page is the inventory of the four loops, in order.
A command that starts the game follows Stop in the scripting skill.

A change to the Android app, an APK, or a bug that shows on Android uses the verify-android skill.
That check is the device result on the Odin 3.

## 1. Host code

This loop uses no game dump and no game process.
It can fail a change in host code or a Python tool.

- `ctest`
- Python unittest: `python3 -m unittest`

The `ctest` recipe and the Python files are under Tier A in [verification.md](verification.md).
The loop is done when the command exits, the test log shows the pass or the failure, and no game process is running.

## 2. One guest function

This loop can fail one guest function.
Launch the **`decompile`** subagent with Task (`subagent_type` `decompile`) for that address or symbol.
The parent procedure is the [`decompile` skill](../decompile/SKILL.md).
Background on checks and the listing is [decomp.md](../../../docs/developer/decomp.md).

A new address in `recomp/hooks.txt` rebuilds every guest file.
`python3 tools/build/build.py` is that rebuild.
Log the bound matrix from host code before you add the address.

## 3. A behavior that should match another run

This loop can fail a behavior that should match another run.
Read [automation.md](../../../docs/developer/automation.md) for `NSMBU_PRESS`, `NSMBU_STICK`, and `NSMBU_REPLAY_INPUT`.
Run `python3 tools/scripting/headless_boot.py` twice, with `NSMBU_EXIT_AT_FRAME` set, and compare the logs the game writes.
Read each `frame_<n>.png` the run writes.
The run stays hidden.
There is no `nsmbu scenario` command.

## 4. A live picture

This loop can fail a live picture of a course, the world map, file select, or the pause menu.
The live-control interface is the `scripting` skill (`.cursor/skills/scripting/SKILL.md`).
Write the check as a file in `tools/scripting/` and leave it there. Run an existing file when it already does this check.
Pass `-s NAME` on the command so the next script uses that game. `python tools/scripting/<file>.py -s NAME` runs it.
`nsmbu.open()` starts the game with no audio.
`nsmbu.close()` quits it.

Do one action.
Then call `nsmbu.status()`.
Then call `nsmbu.screenshot()`.
Read `scene`, `course`, and `map` before you read the screenshot.
Read the log lines this change should write.

A camera-scroll change uses `tools/replay/ground_shift.py`.
The loop is done when that script prints the yellow-block deltas.
The first screen of 1-1 keeps the camera fixed. This script is the check that can fail the change.
After the script prints `class: sample`, add the changelog note for that picture. Follow the changelog skill.
Until that print, [high-fps-jitter.md](../../../docs/research/high-fps-jitter.md) stays the task.
