# Automation runs

The TypeScript `nsmbu` CLI is gone.
One-shot live control is `python3 tools/cli/nsmbu_agent.py`.
`just install-agent` writes `nsmbu-agent` to `~/.local/bin`.
A headless exit-at-frame boot is `python3 tools/scripting/helpers/headless_boot.py` with `NSMBU_EXIT_AT_FRAME` set.
A live look uses the `nsmbu-agent` skill (`docs/developer/commands.md`).
A multi-step check is a Python file that calls the bound `nsmbu` API.
Keep `tools/scripting/` for golden repros and e2e checks.
Put a one-off or variation in a scratch file.
The sections below still name the old `nsmbu test` runner.
Use them for the environment variables and the pass conditions, not as commands to run.

Issue and release game regressions used to belong in playtests.
Use `python3 tools/scripting/helpers/headless_boot.py` when you need exit-at-frame dumps or a fixed `NSMBU_PRESS` timeline.
A recorded course pad log is a playtest (`replay-1-1`, `replay-2-1`).
`replay-bug-1` checks the intro-skip quit lands on `W201`.

## Playtests

`nsmbu test` boots a debug game per case and checks issue and release regressions.
Selected cases run in parallel (default 2 at a time; set `NSMBU_TEST_JOBS` to change).
Each case starts in fast forward (`NSMBU_UNCAPPED=1`) so logic steps are not held to 60 per second.
`course-enter`, `course-enter-120`, `map-shadow-120`, `logic-rate-120`, and `pose-direction-120` set `NSMBU_UNCAPPED=0` because they check a frame rate.
Add or extend a case under `tools/cli/src/playtest/cases/` and register it in `cases/index.ts`.
Reuse helpers in `tools/cli/src/playtest/helpers.ts` (`reachMap`, `loadPack`, `leaveCourse`, `enterCourse`, `quickSaveHere`, and the other exports) before inventing a new flow.
Map round-trips use `leaveCourse` / `enterCourse`.
A direct-open quit uses `Session.leave`.
The map node name, the node position, and the map player come from scripting status.
Scene moves stay inside the case through `Session` helpers (`goto`, `leave`, `status`).

`nsmbu test --list` prints the case names and summaries (the live list).
`nsmbu test opened-course` runs one case.
`--show` leaves the game window on screen and runs one case at a time.
Each case keeps its own save and log file, so `nsmbu/save` stays unread.
Shader cache and settings stay in the shared `nsmbu/` userdata.

Issue links that the cases cover:

- `startup` — [#6](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/6)
- `opening-cinematic`, `save-roundtrip`, `course-enter`, `save-state` — [#12](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/12) and [#14](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/14) (Quick Save / story map / high fps)
- `course-enter-120` — [#15](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/15) at 120 fps
- `map-shadow-120` — [#20](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/20) and [#44](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/44) at 120 fps (world map stays open)
- `logic-rate-120` — [#64](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/64)
- `opened-course` — 0.6.1 course-open / leave-to-map regressions
- `replay-1-1`, `replay-2-1` — recorded course input; the run passes when the player path matches, and `[prof]` in the case log is the course measurement
- `replay-bug-1` — intro skip into 2-1, then quit; the map player must stand on `W201`

Closed-issue coverage outside playtests:

- [#6](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/6) update-only folder — `ctest -R game_folder` and `installer/test_setup.py` `PlayableGameFolder`.
  The `startup` playtest checks that a prepared save stays up.
- [#9](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/9) multiplayer bindings — `ctest -R input_mapping` (`test_issue_9_multiplayer_bindings`).
- [#11](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/11) Windows common-key paste — `installer/test_setup.py` (`test_issue_11_windows_common_key_paste`).
- [#31](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/31) copy saves from another folder — `installer/test_setup.py` `Issue31`.
- [#35](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/35) render scale below native — `ctest -R res_presets`.
- [#45](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/45) Boost Rush Mii draw — `ctest -R mii_draw`.
- [#46](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/46) Android setup without `_multiprocessing` — `python3 recomp/test_pool.py`.
- [#53](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/53), [#54](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/54), and [#67](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/67) base-disc setup — `python3 recomp/test_builds.py` `test_base_disc_stock_hud_hook`.
- [#55](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/55) settings Controls tab on a short window — the controller picture is gone, so the tab is the binding list.
- [#60](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/60) and [#42](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/42) old Intel title-screen path — `ctest -R rendering_path` (needs a Vulkan build).
- [#63](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/63) Vulkan 1.1 without dynamic rendering — the same `rendering_path` test.
- [#64](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/64) logic rate near 60 — playtest `logic-rate-120`.
- [#110](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/110) course graphics copy failure leaving a fence open — `ctest -R gx2_fence`.
- [#82](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/82) World 1 castle cannon null page — `ctest -R cannon_guard`.
  The issue is still open on GitHub.
  The changelog records the fix.
- [#84](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/84) verified copies — `installer/test_setup.py` `Issue84`.
- [#85](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/85) missing game folder shows the full path — `ctest -R game_folder`.
  The issue is still open on GitHub.
  The changelog records the message fix.
- [#7](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/7) shader warm before play — `installer/test_setup.py` `Issue7`.
  The warm run is hidden, muted, and drops a stale shader cache.
- [#12](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/12) quick save reads back — `ctest -R portable_state` and playtest `save-roundtrip`.
- [#17](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/17) resolution, filtering, and FXAA in settings — `installer/test_setup.py` `Issue17` and `ctest -R res_presets`.
- [#27](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/27) and [#33](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/33) Android application id — `python3 tools/android/test_apk_cli.py`.
- [#34](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/34) dedicated GPU over Intel — `ctest -R gpu_choice`.
- [#43](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/43) 1.5x tile matrix stays non-zero — `ctest -R aspect_view`.
- [#44](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/44) map hold skips the extra shadow draw — `ctest -R interp_pacing` (`test_issue_44_map_shadow_draw`).
- [#59](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/59) present mode stays unset — `ctest -R '^env$'`.
  `kPresentFifo` stays the vsync default.
- [#66](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/66) one recompile job stays one — `python3 recomp/test_pool.py` `test_issue_66_one_job_stays_one`.
- [#72](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/72) controller gyro uses the pad sensors — `ctest -R '^motion$'`.
- [#24](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/24), [#30](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/30), and [#38](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/38) ultrawide layout — `ctest -R tv_stretch` and the `widescreen-title` / `widescreen-map-ui` playtests.
- 0.6.2 mismatched color-target freeze — Vulkan renderer smoke (`mismatched_color_targets`).

These closed reports have no separate regression:

- [#39](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/39) has no repro.
- [#52](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/52) is a Tears of the Kingdom report on the wrong repo.
- [#86](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/86) has no camera-off code to lock.

Map reads use the USA v1.3.0 addresses in `docs/developer/course.md` and `decomp/include/course_select/NOTES_map_spawn.md`.
The run needs `game/` and a debug build.
It is not part of `ctest`.
Run it before a release when this machine has a dump.

## Performance benches

`nsmbu bench` is not a playtest.
It opens one visible game window and records the render trace.
A second bench waits until that game is gone.
`nsmbu bench --list` prints the names.
`nsmbu bench load-overworld` presses A through the title and the save file, then loads the world map.
The window stays up until six `[prof]` windows have been recorded on the map.
The run records a render trace for that bench.
`nsmbu bench overworld` uses the same presses, then ignores the title, the save file, and the first eight map windows while the map fills in.
The score is the next six windows.
That run records its own render trace.
The run copies `nsmbu/save` and the display settings, and reuses a shader cache for that bench.
It refuses to start while `nsmbu open` or any other `nsmbu` process is up.

## Scripted boots

Headless boots use `python3 tools/scripting/helpers/headless_boot.py <name>` from the repo root.
The runner copies `nsmbu/save` into that run's save directory, then starts `build/debug/nsmbu` (or another build dir if present) with that save.
Frame dumps land in the run directory as `frame_<n>.png`.
The repo `nsmbu/save` stays unread by the game.

### Steps

1. Set `NSMBU_EXIT_AT_FRAME`.
   Set `NSMBU_DUMP_FRAMES` to the frames you will look at.
   Set `NSMBU_PRESS` and `NSMBU_STICK` when the boot must press buttons.
   `NSMBU_RES_SCALE` defaults to 1.
2. Run `python3 tools/scripting/helpers/headless_boot.py <name>` from the repo root.
   The run is done when the process exits and each dumped `frame_<n>.png` is in the run directory.
3. Read one dumped frame.
   Continue only when that frame is the scene you mean.
4. For a shake check, dump the same consecutive frames at scale 1 and at scale 2.
   Run `python3 tools/frames/flicker.py FIRST LAST DIR` with `DIR` set to the run directory.
   The check is done when both scales have a result and you have looked at one frame from each.

### Environment the script sets

`scripted_boot()` always sets these values:

| Variable | Value | Role |
| --- | --- | --- |
| `NSMBU_USER_DIR` | that run's `user` directory unless already set | Settings and controls are copied from the repo userdata tree; the shader cache starts empty |
| `NSMBU_HIDDEN_WINDOWS` | `1` | Keeps game windows off screen |
| `NSMBU_NO_HOST_INPUT` | `1` | Ignores keyboard, mouse, and gamepad; scripted input only |
| `NSMBU_VK_PRESENT_MODE` | `immediate` | Uncapped present for faster boots |
| `NSMBU_NO_AUDIO` | `1` | Skips opening an audio output device |
| `NSMBU_RES_SCALE` | `1` unless already set | Internal resolution scale (0.5–4) |

`tools/run/launch.py` sets `NSMBU_GAME_DIR` and `NSMBU_SAVE_DIR` on the game process.
That `game/` folder has no `red-pro2.rpx`, so the process exits before the first frame.
A hidden boot that must draw uses `NSMBU_GAME_DIR` pointing at `game/usa-1.3.0` (or `just launch` with an active dump).

### Environment you set

Set these on the command line before the script:

| Variable | Required | Format / notes |
| --- | --- | --- |
| `NSMBU_EXIT_AT_FRAME` | yes | TV frame number; the process quits in order at that frame |
| `NSMBU_DUMP_FRAMES` | when you need PNGs | Comma-separated TV frames, e.g. `7000` or `800,1200,2000` |
| `NSMBU_PRESS` | optional | `from-to:bits` list; see below |
| `NSMBU_STICK` | optional | `from-to:x:y` list; see below |
| `NSMBU_RSTICK` | optional | Same form as `NSMBU_STICK` for the right stick |
| `NSMBU_KEYS` | optional | `from-to:key[+key…]` list of host key ids |
| `NSMBU_RES_SCALE` | optional | Overrides the script default of `1` |
| `NSMBU_MOD_MANAGER_DIR` | when mods must load | Absolute path to userdata that holds `mods/` and `mods.json` |

With `NSMBU_NO_HOST_INPUT` set, the mod manager stays off unless `NSMBU_MOD_MANAGER_DIR` points at a storage tree.
For a normal repo userdata tree, use `NSMBU_MOD_MANAGER_DIR=<repo>/nsmbu`.

### Scripted buttons

`NSMBU_PRESS` holds VPAD bits for inclusive TV-frame ranges.

```text
from-to:hexbits,from-to:hexbits,…
```

`8000` is A.
Use a short pulse, about 20 frames.
A hold that is already down when a dialog opens does not press the button again.
Combine bits with a sum.

- A `8000`, B `4000`, X `2000`, Y `1000`
- L `0020`, R `0010`, ZL `0080`, ZR `0040`
- Plus `0008`, Minus `0004`, Home `0002`
- Up `0200`, Down `0100`, Left `0800`, Right `0400`

### Scripted sticks

`NSMBU_STICK` and `NSMBU_RSTICK` set stick axes for inclusive TV-frame ranges.

```text
from-to:x:y,from-to:x:y,…
```

Positive x is right.
Positive y is up.
Values are typically `-1` to `1`.

### Example

`nsmbu/save` is already past the opening cutscene.
This recipe starts from that save.

```text
NSMBU_PRESS='1800-1820:8000,2600-2620:8000,3400-3420:8000,4200-4220:8000,5000-5020:8000,6300-6340:8000' \
NSMBU_STICK='5400-6000:1:0' \
NSMBU_DUMP_FRAMES=7000 \
NSMBU_EXIT_AT_FRAME=7100 \
python3 tools/scripting/helpers/headless_boot.py w11
```

Frame 7000 is the course.
The picture is the big tree, the bricks, and Mario on the ground.
A world-map boot that stops before that last A is in Boot recipes below.

### Compare two scripted runs

`nsmbu scenario OUT [VAR=value …]` is the compare path.
It boots hidden and muted on a copy of the save, with the user folder, the shader cache, and the states under `OUT`.
It waits for the first logic step of scene `ALIGN` (default `Title`; others are `Map` and `CourseTask`), then records `STEPS` more logic steps (default 300).
A boot that never reaches the scene is retried (`BOOT_TRIES`, default 3) and its log stays next to `OUT` as `OUT.bootfailN.log`.

Environment: `NSMBU_BIN`, `GAME`, `SAVE`, `ALIGN`, `STEPS`, `FIXED_SEED` (default 1), `SHADER_CACHE`, `BOOT_TRIES`, `BOOT_LIMIT`, `RUN_LIMIT` (same roles as before).

`OUT/status.txt` has one line per logic step: step, scene, map, course, pack, and player x, y, z.
`-` marks a value the game does not have yet.
The runtime writes it when `NSMBU_TEST_STATUS_TRACE` is set.
`NSMBU_TEST_ALIGN_SCENE` names the scene (`Title`, `Map`, or `CourseTask`).
The runtime logs `[test] align at logic step N scene=NAME` there and records that TV frame.

`nsmbu compare-runs RUN_A RUN_B [--scene CourseTask]` aligns both runs on the log line `[test] align at logic step N scene=NAME`, rebases the step numbers, and diffs the lines.
It prints the first differing step.
The exit status is 0 for identical runs, 1 for a difference, and 2 when a run never reached the scene.

```text
ALIGN=CourseTask nsmbu scenario OUT_A NSMBU_PRESS='1800-1820:8000'
ALIGN=CourseTask nsmbu scenario OUT_B NSMBU_PRESS='1800-1820:8000'
nsmbu compare-runs OUT_A OUT_B --scene CourseTask
```

With `NSMBU_TEST_FIXED_SEED=1` (the runner default) `NSMBU_PRESS`, `NSMBU_KEYS`, `NSMBU_STICK`, `NSMBU_RSTICK`, and `NSMBU_DUMP_FRAMES` count from the align scene.
The TV frame of that logic step counts as frame 1800.
Frames before it stay raw TV frames, so keep boot presses below 1800.
Dumped files are named with the rebased frame.
`NSMBU_EXIT_AT_FRAME` stays on raw TV frames.
The switch writes no guest state.
It only rebases those frame numbers.

### Mute

The script sets `NSMBU_NO_AUDIO=1` so no output device is opened.
The mix still runs.
Interactive mute is in the settings overlay (` or F12) > Audio.

## Boot recipes

Add a recipe here when a boot, pad timeline, or profile command works a second time.
Each entry is the command, the log line that shows it worked, and what a later press would do.
Full variable lists stay in [env.md](env.md).
Course replay benchmarks stay in [performance.md](performance.md).

### World map

Launch `build/debug/nsmbu` yourself when the run must use `nsmbu/settings.ini` (165 fps interpolation, resolution scale, present mode).
`headless_boot.py` (via `nsmbu.scripted_boot`) forces an immediate present, resolution scale 1, hidden windows, and a copy of the save into a temp run directory.

`NSMBU_USER_DIR` must be the repo `nsmbu/` directory.
A `portable.txt` beside the binary wins over that variable.
Without either one, settings and the shader cache come from `~/.config/nsmbu`.

On a 165 Hz debug boot from `nsmbu/save` (file 0 on the Acorn Plains map), 200 frames between pulses is enough.
The slower 800-frame list in the scripted example above is for walking into a course.
`LOG` is the log file for this boot.

```bash
NSMBU_USER_DIR="$PWD/nsmbu" \
NSMBU_LOG_FILE="$LOG" \
NSMBU_PRESS='600-620:8000,800-820:8000,1000-1020:8000,1200-1220:8000,1400-1420:8000,1600-1620:8000,1800-1820:8000,2000-2020:8000,2200-2220:8000,2400-2420:8000' \
NSMBU_EXIT_AT_FRAME=5600 \
NSMBU_PROFILE=1 NSMBU_VK_STATS=1 NSMBU_NO_AUDIO=1 NSMBU_INTERP_PASS_STATS=1 \
NSMBU_GAME_DIR="$PWD/game/usa-1.3.0" NSMBU_SAVE_DIR="$PWD/nsmbu/save" ./build/debug/nsmbu
```

Done when the log contains `[scene] CourseSelect from save` and later `[prof]` lines are the map.
File select appears around frame 600.
Course select is up before frame 3000.
A settled debug map is about 165 swaps/s, acquire 1.00 per frame, about 60 hold frames out of 120, and about 82 logic steps/s.
Another A after that scene enters the course.
The stick and final A in the scripted example do that on purpose.

`NSMBU_STATE_LOAD_AT` at TV frame 700 does not reach this save.
The guest thread in the state is not alive yet, and a portable load of `slot1.nsstate` fails its checksum against the current save.

### Title and file select

Same save and hidden-window setup as the world-map boot.
`NSMBU_GAME_DIR` is `game/usa-1.3.0` (or use `just launch`).
`NSMBU_ASPECT=21:9` makes the TV target 1707×720.
`NSMBU_DUMP_FRAMES` writes `frame_<n>.png` in the working directory.
A value can list frames or inclusive ranges, for example `480,760-767`.
`NSMBU_DUMP_TITLE=8` writes `title_0000_logic.png` or `title_0000_blend.png` for that many pictures.
It waits until the title course has a player on screen and the TV picture is open past the iris.
`logic` is a game step.
`blend` is an in-between frame drawn at 120 fps.
`NSMBU_VK_PRESENT_MODE=immediate`, `NSMBU_HIDDEN_WINDOWS=1`, `NSMBU_NO_HOST_INPUT=1`, `NSMBU_NO_AUDIO=1`, and `NSMBU_RES_SCALE=1` keep the boot short.

The controller screen is up by frame 200.
The title picture is up by frame 480.
“Press 2!” is on screen from about frame 760 through 920.
One A at frames 860–880 (`8000`) opens the file select by frame 1000.

```bash
NSMBU_USER_DIR="$PWD/nsmbu" \
NSMBU_HIDDEN_WINDOWS=1 NSMBU_NO_HOST_INPUT=1 NSMBU_VK_PRESENT_MODE=immediate \
NSMBU_NO_AUDIO=1 NSMBU_RES_SCALE=1 NSMBU_ASPECT=21:9 \
NSMBU_PRESS='860-880:8000' \
NSMBU_DUMP_FRAMES=1000 NSMBU_EXIT_AT_FRAME=1040 \
NSMBU_GAME_DIR="$PWD/game/usa-1.3.0" NSMBU_SAVE_DIR="$SAVE" ./build/debug/nsmbu
```

Copy `nsmbu/save` into `$SAVE` first.
Done when `frame_1000.png` is the file-select menu.
A menu check should enter `FileSelect` directly instead of waiting out this title.

### Other boots

- `nsmbu test replay-1-1` is the 1-1 course measurement.
  The case log is that measurement.
  The baseline notes are in [performance.md](performance.md).
- `nsmbu status` is the live scene line.
  `scene=CourseSelect` with `map=1` is the world map.
- `NSMBU_LOG_FILE=0` skips the log file.
  Any other path replaces `nsmbu/logs/nsmbu.log`.

## Related test aids

These are separate from scripted headless boots and appear in benches and device checks:

- `NSMBU_RECORD_INPUT` — path of a text log of pad changes, keyed by guest logic step
- `NSMBU_RECORD_COURSE` — course named in the log's `course=` header
- `NSMBU_REPLAY_INPUT` — play that log back and ignore the live pad
- `NSMBU_REPLAY_EXIT` — `none` keeps the game running on live input when the replay input ends
- `NSMBU_REPLAY_TRACE` — log the replay clock arming, control gate, and early step positions
- `NSMBU_TEST_ORIGIN`, `NSMBU_TEST_PRESS`, `NSMBU_TEST_STICK`, `NSMBU_TEST_RSTICK`, `NSMBU_TEST_MODE`, `NSMBU_TEST_END` — timed scenarios after a logic-step origin
- `NSMBU_DUMP_PRESENT`, `NSMBU_DUMP_LOAD_FRAMES`, `NSMBU_CAPTURE` — present / load-path captures (see [vulkan.md](vulkan.md))
- `NSMBU_STATE_LOAD_AT`, `NSMBU_PORTABLE_SAVE_AT` — save-state load points (see [portable-save-states.md](../features/portable-save-states.md))

## Course replay playtests

`replay-1-1` and `replay-2-1` play the pad timelines in `tools/scripting/replays/`.
Each of those cases opens the `course=` pack.
It materializes a temp `.replay` for `NSMBU_REPLAY_INPUT`.
It copies `nsmbu/shadercache` into the case user folder when that cache exists.
`replay-bug-1` opens `2-1` with the intro skip, quits with `leave`, and requires the map player to stand on `W201`.
The run passes when the log reports `player state matched`.
`[prof]` lines in the case log are the course measurement.
The case uses the debug build, fast forward, immediate present, and resolution scale 1.
The window stays off screen unless you pass `--show`.

The `.replay` format is a text input log; [replay-format.md](replay-format.md) lists each line, key, and field.
`NSMBU_RECORD_INPUT` still writes one line each time the pad changes when that variable is set.
`just record NAME` sets that variable to `.tmp/replay/NAME.replay` and starts the debug game.
The step count starts when in-level play begins (`AreaTask` is live), then follows guest logic steps (one per simulation tick, not per rendered frame).
Metadata lines are `key=value`; `#` starts a comment.
`course=` names the course the playtest opens.
`origin=control` arms the step count when the game hands control to the player, so a slow boot does not shift the recording.
Files without `origin=` fall back to arming when the player reaches a recorded `pos=`.
`NSMBU_RECORD_COURSE` supplies the course name when the runtime writes a file.
Each pad line ends with the player position (`x y z`).
Start config lines record `player=`, `lives=`, `player_coins=`, `coins=`, and `mode=`, one per line; playback starts the player with the recorded power-up mode.
`mode=` is `small`, `normal`, `fire`, `mini`, `propeller`, `penguin`, `ice`, `squirrel`, or `psquirrel`; numeric `0`–`8` still loads.
The buttons field is `-` when no button is down, otherwise `+`-joined names such as `A+Y`; legacy hex values still load.
`exit=input` (the default) quits when the recorded input ends; `exit=none` keeps the game running and hands control back to live input.
`NSMBU_REPLAY_EXIT=none` overrides that for one run.
Playback logs the first step where position differs by more than 5 cm, and a match or a mismatch count when it finishes.
A slow boot does not shift later lines.
Legacy `!` and `#` directive files, including `# nsmbu-input` version 1 boot logic steps and v3 `@` witness lines, still load when pointed at by `NSMBU_REPLAY_INPUT`.
`NSMBU_REPLAY_INPUT` applies the latest line whose step is at or before the current step.
Live keyboard, mouse, and gamepad input is replaced for that run.

```text
nsmbu test replay-1-1
nsmbu test replay-2-1
nsmbu test replay-bug-1
```
