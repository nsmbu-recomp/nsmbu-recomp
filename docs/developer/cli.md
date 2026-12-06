# Native executable

There is no TypeScript CLI and no `nsmbu` command on `PATH`.
The game binary is the debug or release executable under `build/`.
Agents talk to a running debug game with `--mcp`.

## Build and launch

`just` runs the common commands. `just` with no arguments lists them.

```bash
just build
just odin
just launch
just replay tools/replay/1-1.replay
just replay tools/replay/1-1.replay --uncapped
just record door 1-1
just decomp
just mcp --open 1-1
```

`just decomp` starts `build/decomp-debug/nsmbu`.
`python3 tools/run/launch.py --decomp` is the same command.
`just decomp -- --mcp` starts that binary muted, with MCP.

The same scripts, without `just`:

```bash
python3 tools/build/build.py
python3 tools/run/launch.py
python3 tools/run/launch.py -- --mcp --open 1-1
```

`tools/run/launch.py` sets `NSMBU_PROFILE`, `NSMBU_VK_STATS`, and `NSMBU_SYNC_STATS` when those variables are unset.
`--no-debug` leaves them unset.
Extra arguments after `--` go to the executable.

A warm build, same compilers and flags, can run `cmake --build build/debug` only.
`tools/build/build.py` runs `cmake -S` first.

## `--mcp`

Debug builds only.
`--mcp` is compiled into debug builds only.
A release build has no MCP server, and `--mcp` prints that it is not in that build.
The debug server listens on `127.0.0.1` only and sets `NSMBU_NO_AUDIO=1`.
There is no token.
The log line `[mcp]` names the URL, and `.tmp/mcp.url` holds that same URL.
`POST /mcp` with no `Authorization` header.
The host must be `127.0.0.1`, `localhost`, or `[::1]`.

Tools:

- `status` — one line: `frame`, `step`, `scene`, `course`, `map`, `pack`, `player`
- `press` — `button` (name or hex) and optional `frames`
- `stick` / `rstick` — `x`, `y`, optional `frames`
- `screenshot` — optional `path`; returns the PNG
- `log` — optional `tag` and `lines`
- `leave` — leave the course
- `goto` — `target` place, such as `1-1`
- `ui`
- `actors` — optional `limit` and `radius`
- `picture` — `paths` array of PNG paths
- `session_close` — quit this process

Button names: `A` `B` `X` `Y` `L` `R` `ZL` `ZR` `Plus` `Minus` `Home` `Up` `Down` `Left` `Right`.
Any other token is hex.

Start the game yourself.
`session_close` is how you stop it.
There is no second session id.

## Replay

`just replay tools/replay/1-1.replay` plays that file in the debug game.
The same command with a bare name, `just replay 1-1`, uses `tools/replay/1-1.replay`.
It sets `NSMBU_REPLAY_INPUT` to the file and opens the `course=` pack with `--open`.
`--uncapped` sets `NSMBU_UNCAPPED=1`: one game step per picture and no frame cap.
Other words go to `tools/run/launch.py`, as in `just replay 1-1 -- --mcp`.
A file with no `course=` line needs a course token such as `1-1`.

## Record

`just record NAME` starts the debug game and writes pad input to `tools/replay/NAME.replay`.
`just record door 1-1` opens course `1-1` and stores that name in the file's `course=` line.
`just record 1-1` writes `tools/replay/1-1.replay` and opens course `1-1`.
The game replaces that file when the course starts.
A path that contains a directory, such as `.tmp/door.replay`, writes that path.
Other words go to `tools/run/launch.py`, as in `just record door 1-1 -- --mcp`.
`just replay NAME` plays the file.

## Scripted boot

`tools/run/scripted-run.sh` runs one hidden boot.
Set `NSMBU_EXIT_AT_FRAME` or the script refuses.
`NSMBU_PRESS` and `NSMBU_STICK` are the pad timeline.
Course pad logs live in `tools/replay/`.
`just replay` plays one of those files.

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
