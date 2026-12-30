# Scripted checks index

Copy an existing script when your goal matches a row below.
Player names point at [levels.md](../world/levels.md), [map-play.md](../world/map-play.md), and [scenes.md](../world/scenes.md).
Host-only tests (`ctest`, installer) stay in [automation.md](../../developer/automation.md).

## Live scripts in `tools/scripting/`

| Goal | Pack / place | Pass hint | Script | Session |
| --- | --- | --- | --- | --- |
| Boot status | `1-1` optional | prints `status()` | `checks/status.py` | `-s NAME` |
| Wait for scene | `CourseTask`, `Title`, … | scene matches | `checks/wait_scene.py` | `-s NAME` |
| Spawn Yoshi cheat | any course with assets | `profile=442` in `actors()` | `checks/spawn_yoshi.py` | `-s yoshi` |
| Map View L in/out | overworld | zoom toggles | `checks/map_view_exit.py` | `-s mapview` |
| Pause quit (walked save) | `1-2` | map node **W102**, stick moves | `checks/map_exit_walk.py` | `-s exitmatch` |
| Pause quit (`--open`) | `1-2` | same as walk path | `checks/map_exit_open.py` | `-s exitmatch` |
| Headless frame dump | env `NSMBU_EXIT_AT_FRAME` | process exits | `helpers/headless_boot.py` | name arg |
| Invisible Bowser ([#77](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/77)) | `8-43` area 3 entrance 11 | profile 374/725 in the final arena; do not use entrance 7 on directed open | `probes/bowser/bowser_bridge.py` | `-s bowser77` |
| Noclip does not kill | `1-1` | stays in the course below the floor, then rises | `checks/noclip_alive.py` | `-s noclip` |
| Invincible does not kill | `1-1` | stays in the course below the floor; Super Star and Noclip off | `checks/invincible_alive.py` | `-s invincible` |
| Library helpers | `1-1` | actor rows, screenshot, fly cheats, pause quit to the map | `checks/library_helpers.py` | `-s libhelp` |
| 1-1 ground step at 120 fps | `1-1` | yellow-block deltas / `class:` line | `checks/ground_shift.py` | `-s ground` |
| GamePad touch and controller role | `1-1` | pause Continue closes; Change Controller reaches Boost Mode and closes the pickup prompt; log has `[pad] role` | `probes/pad/gamepad_touch_check.py` | `-s padrole` |
| Player 2 scripting pad | `1-1` | player 2 connects, A reaches KPAD, player 1 teleports, player 2 disconnects | `checks/player_connect.py` | `-s p2pad` |
| New mod on Mods | `1-1` | opens the New mod dialog, creates empty `level-mod`, reopens that dialog from **Edit Mod Metadata**, keeps the folder id after **Save**, keeps level buttons hidden until **Edit mod** is on, adds `1-1`, `1-2`, and `1-25`, shows the English name on each picker row, stub editor gets `-level` for each copy, a change stays put while **Hot reload level on change** is off, then that box on lets a change reload `1-1` in place, and **Reload** leaves `1-1` and enters it again | `checks/level_mod_ui.py` | `-s levelmod` |
| Mods reload paths | `1-1` | a watched save and a burst of writes stay in `1-1` and log an in-place reload, then **Reload** leaves `1-1`, enters it again, and logs a hard reload | `checks/level_mod_reload_inplace.py` | `-s levelreload` |
| Mods reload Goomba pose | `1-1` | a Goomba moved onto a later platform stays there after **Open** and after two in-place reloads, and Mario can stand on that platform | `checks/level_mod_reload_goomba.py` | `-s goombareload` |
| Pack reload smoke | `1-1` | leave and re-enter, restore Mario's pose, then reload in place | `reload/reload_smoke.py` | `-s reload` |
| Mods reload terrain | `1-1` | a raised ground block and a moved background strip appear after an in-place reload, Mario stands on that block, and a later tileset and actor-archive edit still leaves him on the block with the Goomba present | `checks/level_mod_reload_terrain.py` | `-s terrainreload` |
| Open a Mods level | `1-2` | **Edit** starts Pyamoto once, then **Open** enters that pack the same way `--open` does | `checks/level_mod_open.py` | `-s levelopen` |
| Scaled desktop window pixels | title | present capture matches the high-density pixel size, and Settings is on the picture | `checks/hidpi_present.py` | `-s hidpi` |
| Startup window size | title | 1880x1080 stays that size at 720p and at 2160p, and a window moved off the primary display returns there | `checks/window_startup_size.py` | `-s winsize` |

Run with `nsmbu-agent py -s NAME FILE`.

```bash
nsmbu-agent py -s play checks/wait_scene.py -- CourseTask 1-1
nsmbu-agent py -s exitmatch checks/map_exit_walk.py   # then map_exit_open.py after close
```

## Map and course regression anchors

| Player phrase | Pack | Node / status | Why it matters |
| --- | --- | --- | --- |
| First level | `1-1` | `W101`, `CourseTask` | default boot, `replay-1-1` |
| Desert 2-1 | `2-1` | `W201` | intro-skip quit ([#102](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/102) family) |
| Tilted Tunnel quit | `1-2` | `W102`, `map_lock=0` | `--open` map return, `opened-course` |
| Ludwig airship | `7-37` | airship node | long course stability ([#110](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/110)) |
| Morton castle / cannon | `2-23` area | castle chain | cannon scene ([#133](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/133)) |
| Final Peach / Bowser | `8-42`, `8-43` | world 8 castle | boss scenes ([#77](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/77), [#99](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/99)) |

Automated quit to **W201** uses `leave()` after directed open of `2-1` (`replay-bug-1` in [automation.md](../../developer/automation.md)).

## Playtest names (when `nsmbu test` is available)

| Case | Checks |
| --- | --- |
| `opened-course` | `--open` then leave → correct map pose |
| `replay-bug-1` | `2-1` intro skip → quit on **W201** |
| `replay-1-1`, `replay-2-1` | recorded pad in course |
| `widescreen-title`, `widescreen-map-ui` | 21:9 layout ([#24](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/24), [#30](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/30), [#38](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/38)); see [layouts.md](../presentation/layouts.md) |
| `course-enter`, `map-shadow-120` | enter course / map render at high fps |

Environment variables for headless timelines: [automation.md](../../developer/automation.md).

## Replays and measurements

| Source | Course | Use |
| --- | --- | --- |
| `tools/scripting/replays/course_1_1.py` | `1-1` | scroll camera / `[prof]` course measure |
| `tools/scripting/replays/course_2_1.py` | `2-1` | second world replay |

`just replay 1-1` materializes the Python timeline to a temp `.replay` for `NSMBU_REPLAY_INPUT`.
See [replay-format.md](../../developer/replay-format.md).
The ground-step check is `tools/scripting/checks/ground_shift.py` above.

## Before you write a new script

1. Name the **pack** and **node** using [levels.md](../world/levels.md).
2. Pick **scene** waits from [scenes.md](../world/scenes.md).
3. Pick **input** from [controllers-and-input.md](../input/controllers-and-input.md).
4. Search this file and `tools/scripting/` for an existing check.
5. If this is a lasting repro or e2e check, add it under `tools/scripting/`.
   Otherwise keep the file as a scratch script.
   Pass `-s NAME` on every run ([nsmbu-agent skill](../../../.cursor/skills/nsmbu-agent/SKILL.md)).

## Related issues (input and UI, not map pose)

| Issue | Topic | Doc |
| --- | --- | --- |
| [#103](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/103) | title face buttons | [players-and-saves.md](../player/players-and-saves.md), [controllers-and-input.md](../input/controllers-and-input.md) |
| [#101](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/101) | file-select layout mod crash | file select `scene=FileSelect` |
| [#105](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/105) / [#114](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/114) | file-select confirm | [controllers-and-input.md](../input/controllers-and-input.md) |

Close the game when you finish:

```bash
nsmbu-agent py -s NAME checks/close.py
```
