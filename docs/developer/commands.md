# Native executable

There is no TypeScript CLI and no `nsmbu` command on `PATH`.
The game binary is the debug or release executable under `build/`.
`just scripting` runs one inline Python script against one debug game. `-s NAME` selects that game so more than one can stay open.

## Build and launch

`just` runs the common commands. `just` with no arguments lists them.

```bash
just build
just launch
just replay tools/replay/1-1.replay
just replay tools/replay/1-1.replay --uncapped
just record door 1-1
just decomp
just mcp --open 1-1
```

`just decomp` starts `build/decomp-debug/nsmbu`.
`python3 tools/run/launch.py --decomp` is the same command.
`just mcp` sets `NSMBU_NO_AUDIO=1` and starts the debug game in the foreground.
`open()` in that script starts that same game in the background.

The same scripts, without `just`:

```bash
python3 tools/build/build.py
python3 tools/run/launch.py
python3 tools/run/launch.py -- --open 1-1
NSMBU_NO_AUDIO=1 python3 tools/run/launch.py -- --open 1-1
```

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
`open()` starts one muted debug game in the background.
It copies `game/scripting-save/` into that session's save first. The game writes `nsmbu/sessions/` and leaves `game/scripting-save/` alone.
`close()` quits it.
A debug build listens on `127.0.0.1`.
The log line `[agent]` names the URL.
The listener is not built for Windows.

## Replay

`just replay tools/replay/1-1.replay` plays that file in the debug game.
The same command with a bare name, `just replay 1-1`, uses `tools/replay/1-1.replay`.
It sets `NSMBU_REPLAY_INPUT` to the file and opens the `course=` pack with `--open`.
`--uncapped` sets `NSMBU_UNCAPPED=1`: one game step per picture and no frame cap.
Other words go to `tools/run/launch.py`, as in `just replay 1-1 -- --trace`.
A file with no `course=` line needs a course token such as `1-1`.

## Record

`just record NAME` starts the debug game and writes pad input to `tools/replay/NAME.replay`.
`just record door 1-1` opens course `1-1` and stores that name in the file's `course=` line.
`just record 1-1` writes `tools/replay/1-1.replay` and opens course `1-1`.
The game replaces that file when the course starts.
A path that contains a directory writes that path.
Other words go to `tools/run/launch.py`, as in `just record door 1-1 -- --trace`.
`just replay NAME` plays the file.

## Scripted boot

`tools/run/scripted-run.sh` runs one hidden boot.
Set `NSMBU_EXIT_AT_FRAME` or the script refuses.
`NSMBU_PRESS` and `NSMBU_STICK` are the pad timeline.
Course pad logs live in `tools/replay/`.
`just replay` plays one of those files.

## Decomp compare

`just decomp-compare` starts the recompiled game and the decomp build together.
Both boots are hidden.
The tool logs each status difference while both boots run.
Set `NSMBU_EXIT_AT_FRAME` or pass `--exit-frame`.
The details are in [Decomp accuracy](../research/decomp-accuracy.md).

## Other Python tools

- `recomp/analyze.py` — branch islands in recomp output
- `tools/rpx/ppcdis.py` — disassemble guest `.text`
- `tools/frames/flicker.py` — compare frame dumps
- `tools/bench/bench_lib.py` — save-state A/B statistics
- `tools/shader/shaderprep.py` — Metal shader head-start cache

Host tests are CTest targets.

```bash
ctest --test-dir build/debug --output-on-failure
```
