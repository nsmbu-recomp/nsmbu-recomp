---
name: scripting
description: "Drive the live NSMBU debug game from nsmbu-agent or a live script. Pass -s NAME so the next command uses that game. Use when you start, press, stick, teleport, fly with Noclip, read status, screenshot, or close. Name places from docs/game/."
---

# scripting

Use `nsmbu-agent` for one-shot start, status, pad, screenshot, or stop.
A multi-step check is a Python file that calls the bound `nsmbu` API.
The shared `nsmbu` library lives in `tools/cli/nsmbu`.
Run that file with `nsmbu-agent py -s NAME FILE`.
The one-shot CLI workflow is the `nsmbu-agent` skill.
If the shell cannot find `nsmbu-agent`, run `just install-agent` from the repo root.

## Catalog

`tools/scripting/` holds golden repros and e2e checks.
Reuse a catalog file that already covers the check.
Add a new file there only for a lasting repro or e2e check.
Keep that folder as clean examples.
Put a one-off, debug, or variation script in a scratch file outside that folder.
A catalog path on `py` is relative to `tools/scripting/`.
A scratch file uses its own path.
Name a catalog file for the check.
Leave a catalog file in that folder when the run finishes.
Search `docs/game/script/script-checks.md` before you add a catalog file.

## Gameplay names

Read `docs/game/README.md` before you invent a course token, a scene name, a power-up, or an overlay label.
That folder maps player language to the strings this API accepts.

| You are naming | Page |
| --- | --- |
| A level (`1-1`, Acorn Plains Way, `W101`) | `docs/game/world/levels.md` |
| A sub-area (`course3.bin`) or entrance id | `docs/game/world/areas-and-entrances.md` |
| A screen or `status()` field | `docs/game/world/scenes.md` |
| A form (Flying Squirrel, Fire Mario) | `docs/game/player/power-ups.md` |
| An enemy or `profile=` in `actors()` | `docs/game/player/actors.md` |
| A Settings tab or a pause button | `docs/game/input/menus.md` |
| A save file, slot, or player | `docs/game/player/players-and-saves.md` |
| `press`, `stick`, or pause navigation | `docs/game/input/controllers-and-input.md` |
| Map quit, Map View, `map_lock` | `docs/game/world/map-play.md` |
| An existing regression script | `docs/game/script/script-checks.md` |
| Challenge, Boost Rush, Coin Battle | `docs/game/modes/README.md` |
| Midway, Star Coins, `cp` | `docs/game/modes/progress.md` |
| Luigi U or combo dump | `docs/game/modes/luigi-u.md` |
| 21:9 or ultrawide screenshots | `docs/game/presentation/layouts.md` |
| `open`, `goto`, `teleport`, and `--open` | `docs/game/script/scripting.md` |

Pass `-s NAME` on the command.
`--session NAME` is the same flag.
`py` requires that name.
The same `-s` on the next script uses that game.
Each name is its own process, save, and log.
The file calls the bound `nsmbu` API.
`nsmbu.name()` is that session name.

```bash
nsmbu-agent py -s play checks/status.py
nsmbu-agent -s play status get
nsmbu-agent -s play session stop
```

```python
import nsmbu

nsmbu.open()
nsmbu.open("8-43", area=3, entrance=11)  # course file + NextGoto
nsmbu.press("A")
print(nsmbu.status())
```

```python
import nsmbu

nsmbu.open("1-1").press("A").stick(1, 0, frames=30)
print(nsmbu.status())
nsmbu.close()
```

## Stop

The game process stays up until you stop it.
Leave the game open between scripts on the same `-s`.
Quit only that session: the last script calls `nsmbu.close()`, or you run `nsmbu-agent -s NAME session stop`.
Prefer that named close, never `pkill`, `killall`, or a pattern kill on the game binary, those hit every NSMBU process on the machine, including other agents' sessions.
After `nsmbu.close()`, the next `nsmbu.open()` starts a new process and copies the save again.

A launch that waits on the game process sets `NSMBU_EXIT_AT_FRAME` before it starts, or runs under `timeout`.
`tools/run/launch.py` and the just recipes that call it wait on that process.
A multi-step check is a Python file that imports `nsmbu`.
Headless exit-at-frame boots use `python3 tools/scripting/helpers/headless_boot.py NAME` or call `nsmbu.scripted_boot(name)` from your own script.
Set `NSMBU_EXIT_AT_FRAME` first.
That path copies `nsmbu/save` into a temp run dir and does not start the scripting listener.

The save is `nsmbu/sessions/NAME/`.
Each `nsmbu.open()` that starts the game copies `game/scripting-save/` (`common/rp_savedata.dat` and `user/rp_personal_savedata.dat`) into that directory before launch.
`game/scripting-save/` is gitignored and the game does not write it.
The TV window title ends with `[NAME]`.

Quit a session that is already open with:

```bash
nsmbu-agent -s play session stop
```

Open a game and print status with:

```bash
nsmbu-agent -s play session start
nsmbu-agent -s play session start --open 1-1
nsmbu-agent -s play status get
```

Wait until a named goal matches with:

```bash
nsmbu-agent -s play wait scene Title
nsmbu-agent -s play wait scene CourseTask --pack 1-1
nsmbu-agent -s play wait course --pack 1-1
nsmbu-agent -s play wait map --node W101
nsmbu-agent -s play wait player
nsmbu-agent -s play wait frames 90
nsmbu-agent -s play wait overlay "Enable cheats" --checked 1
```

## Fail fast

A wait ends when the goal is met, the game freezes, the screen stops changing, or a registered fail fires.
`nsmbu.wait(ready)` polls `status()` until `ready` returns true.
It raises `GameError` with `stalled` when `frame` and `step` stay still for 20 seconds.
It raises `GameError` with `no progress` when scene, pack, entering, course, and map stay still for 12 seconds.
Boot, Flow, an empty scene, a set `entering` value, and Map or CourseSelect with `course` set keep that 12 second timer paused.
`timeout` is the backstop.
It is 90 seconds unless the call sets another one.
`nsmbu-agent wait scene`, `wait course`, and `wait map` use 180 seconds because a course load can sit on Map.
`nsmbu.check(ready)` reads `status()` once and raises `GameError` when the goal is already missed.
End the script on `wait` or `check` for the goal.
Exit 0 means that goal happened.

Register script-wide fails up front so a death or wrong screen cuts the run early:

```python
nsmbu.fail_when(nsmbu.left_course, "mario died")
nsmbu.fail_when(nsmbu.left_pack("1-1"), "left 1-1")
nsmbu.watch(quiet=5)  # still screen fails after 5s on later wait/pulse
```

`nsmbu.left_course` is true on Map/CourseSelect with `course` off (death or quit).
`nsmbu.no_player` is true when the player snapshot is missing in a live course.
`nsmbu.clear_fails()` drops the registered preds.
`wait`, `check`, and `pulse` all honor them.
`nsmbu.watch(quiet=5)` shortens the still-screen timer for later waits and for pulse.
Pass `quiet=None` on one call, or `nsmbu.watch(quiet=None)`, when a load must sit until `timeout`.

Pass `progress` when the goal is a map node or an actor and those screen fields stay still.
`progress` is a function of the status object.
Call `nsmbu.pulse(status)` inside a custom loop so a frozen frame, a still screen (when watch quiet is set), or a fail_when pred still raises.
`still=True` also raises when the screen stays still, with the same boot and course-load pause as `wait`.
Let that `GameError` leave the loop.

Run the file under `timeout` set to that budget plus 15 seconds.

```bash
timeout 105 nsmbu-agent py -s play checks/check.py
```

`nsmbu-agent wait scene`, `wait course`, and `wait map` use a 180 second timeout because a course load can sit on Map.
Ask the tool to wait 20 seconds, then read the output.
A new line means the run is moving: wait another 20 seconds, until `timeout` stops it.
Fifteen seconds with no new line means the run is stuck: stop that process.
Report that exit status and stop.

`nsmbu.open` starts the game with no audio when no game is listening.
The TV window opens on the primary display and does not take focus.
A course token such as `1-1` is a launch argument.
Extra words go to `tools/run/launch.py`.
If the game is already open, `nsmbu.open` with arguments fails.
Call `nsmbu.goto` to change place.
If a listener is already up, `nsmbu.open()` with no arguments attaches to that process.
A hidden scripted run is that process.
Call `nsmbu.close()`, then `nsmbu.open()` again, when you need the TV window.
`nsmbu.close` quits the game.

Read `nsmbu.status()` after each action.
Read `scene`, `course`, and `map` before you read a screenshot.
`print(nsmbu.status())` looks like:

```text
frame=120 step=118 scene=CourseTask course=1 map=0 pack=1-1 player=(0, 0, 0)
```

## Calls

```python
nsmbu.status()
nsmbu.debug_dump()  # same as pressing L; writes logs/debug.txt
nsmbu.fail_when(nsmbu.left_course, "mario died")
nsmbu.watch(quiet=5)
nsmbu.wait(lambda s: s.scene == "CourseTask" and s.pack == "1-1")
nsmbu.wait_scene("CourseTask", pack="1-1")
nsmbu.wait_course(pack="1-1")
nsmbu.wait_player()
nsmbu.wait_map(node="W101")
nsmbu.wait_frames(90)
nsmbu.wait_step(90)
nsmbu.wait_overlay("Enable cheats", checked=1)
nsmbu.check(lambda s: s.scene == "Title")
nsmbu.press("A", frames=20)
nsmbu.stick(0, 1, frames=20)
nsmbu.rstick(0, -1)
nsmbu.teleport(1000, -200)
nsmbu.screenshot("shot.png")
nsmbu.screenshot("pad.png", drc=True)
nsmbu.log(tag="scripting", lines=40)
nsmbu.leave()
nsmbu.goto("1-1")
nsmbu.reload_pack()  # leave + re-enter current pack (Phase 1 hot reload)
nsmbu.soft_reload()  # same, then teleport back to the old pose (Phase 2a)
nsmbu.soft_reload(inplace=True)  # keep CourseTask; inject courseN.bin + Bg (Phase 2b)
nsmbu.ui()
nsmbu.actors(limit=16, radius=400)
nsmbu.actor_rows(limit=16, radius=400)
nsmbu.find_profile(442)
nsmbu.profile_name(467)  # English name from actor_profiles.json
nsmbu.boot_settings(resScale=2, drcMode=1)
nsmbu.clear_boot_cheats()
nsmbu.settings(cheatsEnabled=True, noclip=True, superStar=False)
nsmbu.setting("infiniteTime", True)
nsmbu.fly_cheats()
nsmbu.reach_map()
nsmbu.menu_quit()
nsmbu.overlay()
nsmbu.overlay_open("cheats")
nsmbu.overlay_click("Yoshi by player 1")
nsmbu.overlay_close()
nsmbu.picture("a.png", "b.png")
nsmbu.close()
```

`nsmbu.settings` / `nsmbu.setting` write `settings.ini` keys and apply live cheats without opening Settings.
Use the overlay only for one-shot controls such as **Yoshi by player 1**.
`nsmbu.setting("resScale", 2)` changes the live internal resolution.
`nsmbu.boot_settings(**keys)` merges keys into that session `settings.ini` before `nsmbu.open`.
Boot-only keys such as `drcMode` must be in the file before launch.
`nsmbu.clear_boot_cheats()` writes `noclip=0` and `superStar=0` so the next launch can spawn Mario.
`nsmbu.fly_cheats()` turns on cheats, Noclip, and Infinite time, and leaves Super Star off.
`nsmbu.reach_map()` opens or attaches, then presses A through the menus until the world map has a node name.
It returns at once when the map is already ready, and it raises when a course is live.
`nsmbu.menu_quit()` quits a live course from the pause menu and waits for the map.

`nsmbu.press` takes a button name or a hex value.
`frames` defaults to 20.
Button names: `A` `B` `X` `Y` `L` `R` `ZL` `ZR` `Plus` `Minus` `Home` `Up` `Down` `Left` `Right`.
`nsmbu.stick` and `nsmbu.rstick` take `x` and `y` from -1 to 1.

## Teleport

`nsmbu.teleport(x, y, z=None, player=1)` snaps that player to those world coordinates.
Players are numbered 1 through 4.
Omit `z` to keep the current height.
The values match `status().player` for player 1.
Raise when there is no player actor yet.
Turn **Noclip** on before a mid-air snap so gravity does not drop him.
A stick fly still works, teleport is the fast path when you already know the goal.
`tools/scripting/checks/teleport_smoke.py` is the pattern.

## Fly

Cross a course with **Noclip**.
Gravity, collision, hits, and pits stay off, so the stick is the whole path.
Prefer `nsmbu.teleport` when the goal coordinates are known, use the stick for a short crawl or a watch loop.
Leave **Super Star** off unless the check is the star itself.
That cheat plays the star music and paints the rainbow.
`tools/scripting/checks/noclip_alive.py` is the pattern.

Turn **Noclip** on after Mario is standing in the course.
A saved `noclip=1` in `nsmbu/sessions/NAME/settings.ini` starts the next launch already flying, before he spawns.
Call `nsmbu.clear_boot_cheats()` before `nsmbu.open` when this session flew last time.
Prefer `nsmbu.fly_cheats()` so Settings never flashes on screen.
Turn on **Infinite time** when the path is longer than the course timer.

Positive `x` on `nsmbu.stick` is right and positive `y` is up.
Read `status().player` after the hold and hold again until `x` or `y` has reached the goal.
`actors()` omits that player.
A directed open can keep `scene=Map` and player `z` at 3000 while he is already on the floor.
He is standing when `abs(x) > 50` and `y < -200`.
`nsmbu.wait_course` waits for that pose, and for `area` and `course` on `status()`.
Turn **Noclip** off when a later check needs gravity or damage.

`nsmbu.screenshot` writes a PNG and returns the path.
With no path, the file is `game-shot-NAME.png` under the system temp `nsmbu-recomp` directory.
Pass `drc=True` to capture the GamePad.
The call waits until the PNG header is readable.
Pass `size=(width, height)` when the capture must match that pixel size.
`nsmbu.log` returns the newest lines.
`tag` keeps lines that contain that log tag.
`lines` defaults to 40.
`nsmbu.picture` writes one TV frame to each path.
`nsmbu.ui` returns overlay, menu, and button rows.
A selected row starts with `*`.
`nsmbu.overlay` returns the settings state and one row for each control in the last drawn frame.
`tab` is the open tab id.
Each item has `name`, `id`, the normalized rect, and `checked` when it is a toggle.
`nsmbu.overlay_open(tab)` opens Settings and selects that tab.
`nsmbu.overlay_close()` closes it.
`nsmbu.overlay_click(name)` clicks a control by its visible name.
It retries while the overlay or a tab is still drawing.
`nsmbu.overlay_click(x=..., y=...)` clicks a point in the TV window from 0 to 1.
The click holds the button one frame, then releases it.
`nsmbu.actors` returns one actor on each line.
`nsmbu.actor_rows` returns those rows as dicts with `profile`, `x`, `y`, `z`, `vx`, `vy`, and `vz`.
`nsmbu.find_profile(id)` returns the first matching row, or `None`.
`nsmbu.status` returns an object with `frame`, `step`, `scene`, `course`, `map`, `pack`, `player`, `area`, `node_name`, `map_lock`, `map_x`, `node_x`, `map_players`, `banner`, and `course_file`.
`print(nsmbu.status())` still prints the short line.
File reads use the builtin `open`.
Saved map-exit scripts are `tools/scripting/checks/map_exit_walk.py` and `tools/scripting/checks/map_exit_open.py`.
Run the walk script first.
Wait until that game is closed.
Then run the open script.

```bash
nsmbu-agent py -s exitmatch checks/map_exit_walk.py
nsmbu-agent py -s exitmatch checks/map_exit_open.py
```

Both quit from the pause menu.
Plus is pressed once.
The stick moves onto Quit.
The map prompt starts on Cancel, and Right selects OK.
`nsmbu.leave()` skips that menu.
The notes are in `docs/developer/commands.md`.

A call that fails raises `nsmbu.GameError`.
An uncaught error exits non-zero.
Rebuild the debug game after this listener changes.
The log line `[scripting]` names the URL.
The listener is local to this machine.
It is not built for Windows.
