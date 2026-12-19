---
name: scripting
description: "Drive the live NSMBU debug game from nsmbu-agent or a tools/scripting file. Pass -s NAME so the next command uses that game. Use when you start, press, stick, teleport, fly with Noclip, read status, screenshot, or close. Name places from docs/game/."
---

# scripting

Use `nsmbu-agent` for one-shot start, status, pad, screenshot, or stop.
Write a multi-step check as a file in `tools/scripting/`, next to the `nsmbu/` package.
Leave that file when the run finishes.
Run an existing file with `nsmbu-agent script run`.
Name the file for the check.
The one-shot CLI workflow is the `nsmbu-agent` skill.
If the shell cannot find `nsmbu-agent`, run `just install-agent` from the repo root.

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
The same `-s` on the next script uses that game.
Each name is its own process, save, and log.

```bash
nsmbu-agent -s play script run press_a.py
nsmbu-agent -s play status get
nsmbu-agent -s play session stop
```

```python
import nsmbu

session = nsmbu.session("play")
session.open()
session.open("8-43", area=3, entrance=11)  # course file + NextGoto
session.press("A")
print(session.status())
```

```python
import nsmbu

nsmbu.open("1-1").press("A").stick(1, 0, frames=30)
print(nsmbu.status())
nsmbu.close()
```

Bind the handle as `session`, not a name that echoes the string.
`nsmbu.session(NAME)` parses `-s` / `--session` and strips them from `sys.argv`.
`-s` wins over the string argument.
With no `-s`, the string is the script default.
With `-s play`, module-level calls such as `nsmbu.open` use `play`.

## Stop

The game process stays up until you stop it.
Leave the game open between scripts on the same `-s`.
Quit only that session: the last script calls `session.close()` or `nsmbu.close()`, or you run `nsmbu-agent -s NAME session stop`.
Prefer that named close, never `pkill`, `killall`, or a pattern kill on the game binary, those hit every NSMBU process on the machine, including other agents' sessions.
After `session.close()`, the next `session.open()` starts a new process and copies the save again.

A launch that waits on the game process sets `NSMBU_EXIT_AT_FRAME` before it starts, or runs under `timeout`.
`tools/run/launch.py` and the just recipes that call it wait on that process.
A multi-step check is a file in `tools/scripting/` that imports `nsmbu`.
Headless exit-at-frame boots use `python3 tools/scripting/headless_boot.py NAME` or call `nsmbu.scripted_boot(name)` from your own script.
Set `NSMBU_EXIT_AT_FRAME` first.
That path copies `nsmbu/save` into a temp run dir and does not start the scripting listener.

The save is `nsmbu/sessions/NAME/`.
Each `session.open()` that starts the game copies `game/scripting-save/` (`common/rp_savedata.dat` and `user/rp_personal_savedata.dat`) into that directory before launch.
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

Wait until the status scene matches with:

```bash
nsmbu-agent -s play wait scene Title
nsmbu-agent -s play wait scene CourseTask --pack 1-1
```

## Fail fast

A wait ends when the goal is met, the game freezes, the screen stops changing, or a registered fail fires.
`session.wait(ready)` polls `status()` until `ready` returns true.
It raises `GameError` with `stalled` when `frame` and `step` stay still for 20 seconds.
It raises `GameError` with `no progress` when scene, pack, entering, course, and map stay still for 12 seconds.
Boot, Flow, an empty scene, a set `entering` value, and Map or CourseSelect with `course` set keep that 12 second timer paused.
`timeout` is the backstop.
It is 90 seconds unless the call sets another one.
`nsmbu-agent wait scene` uses 180 seconds because a course load can sit on Map.
`session.check(ready)` reads `status()` once and raises `GameError` when the goal is already missed.
End the script on `wait` or `check` for the goal.
Exit 0 means that goal happened.

Register script-wide fails up front so a death or wrong screen cuts the run early:

```python
session.fail_when(nsmbu.left_course, "mario died")
session.fail_when(nsmbu.left_pack("1-1"), "left 1-1")
session.watch(quiet=5)  # still screen fails after 5s on later wait/pulse
```

`nsmbu.left_course` is true on Map/CourseSelect with `course` off (death or quit).
`nsmbu.no_player` is true when the player snapshot is missing in a live course.
`session.clear_fails()` drops the registered preds.
`wait`, `check`, and `pulse` all honor them.
`session.watch(quiet=5)` shortens the still-screen timer for later waits and for pulse.
Pass `quiet=None` on one call, or `session.watch(quiet=None)`, when a load must sit until `timeout`.

Pass `progress` when the goal is a map node or an actor and those screen fields stay still.
`progress` is a function of the status object.
Call `session.pulse(status)` inside a custom loop so a frozen frame, a still screen (when watch quiet is set), or a fail_when pred still raises.
`still=True` also raises when the screen stays still, with the same boot and course-load pause as `wait`.
Let that `GameError` leave the loop.

Run the file under `timeout` set to that budget plus 15 seconds.

```bash
timeout 105 nsmbu-agent -s play script run check.py
```

`nsmbu-agent wait scene` uses a 180 second timeout because a course load can sit on Map.
Ask the tool to wait 20 seconds, then read the output.
A new line means the run is moving: wait another 20 seconds, until `timeout` stops it.
Fifteen seconds with no new line means the run is stuck: stop that process.
Report that exit status and stop.

`session.open` starts the game with no audio when no game is listening.
The TV window opens on the primary display and does not take focus.
A course token such as `1-1` is a launch argument.
Extra words go to `tools/run/launch.py`.
If the game is already open, `session.open` with arguments fails.
Call `session.goto` to change place.
If a listener is already up, `session.open()` with no arguments attaches to that process.
A hidden scripted run is that process.
Call `session.close()`, then `session.open()` again, when you need the TV window.
`session.close` quits the game.

Read `session.status()` after each action.
Read `scene`, `course`, and `map` before you read a screenshot.
`print(session.status())` looks like:

```text
frame=120 step=118 scene=CourseTask course=1 map=0 pack=1-1 player=(0, 0, 0)
```

## Calls

```python
session = nsmbu.session("play")
session.status()
session.debug_dump()  # same as pressing L; writes logs/debug.txt
session.fail_when(nsmbu.left_course, "mario died")
session.watch(quiet=5)
session.wait(lambda s: s.scene == "CourseTask" and s.pack == "1-1")
session.check(lambda s: s.scene == "Title")
session.press("A", frames=20)
session.stick(0, 1, frames=20)
session.rstick(0, -1)
session.teleport(1000, -200)
session.screenshot("shot.png")
session.log(tag="scripting", lines=40)
session.leave()
session.goto("1-1")
session.reload_pack()  # leave + re-enter current pack (Phase 1 hot reload)
session.soft_reload()  # same, then teleport back to the old pose (Phase 2a)
session.soft_reload(inplace=True)  # keep CourseTask; inject courseN.bin + Bg (Phase 2b)
session.ui()
session.actors(limit=16, radius=400)
nsmbu.profile_name(467)  # English name from actor_profiles.json
session.settings(cheatsEnabled=True, noclip=True, superStar=False)
session.setting("infiniteTime", True)
session.overlay()
session.overlay_open("cheats")
session.overlay_click("Yoshi by player 1")
session.overlay_close()
session.picture("a.png", "b.png")
session.close()
```

`session.settings` / `session.setting` write `settings.ini` keys and apply live cheats without opening Settings.
Use the overlay only for one-shot controls such as **Yoshi by player 1**.

`session.press` takes a button name or a hex value.
`frames` defaults to 20.
Button names: `A` `B` `X` `Y` `L` `R` `ZL` `ZR` `Plus` `Minus` `Home` `Up` `Down` `Left` `Right`.
`session.stick` and `session.rstick` take `x` and `y` from -1 to 1.

## Teleport

`session.teleport(x, y, z=None, player=0)` snaps the player to those world coordinates.
Omit `z` to keep the current height.
The values match `status().player`.
Raise when there is no player actor yet.
Turn **Noclip** on before a mid-air snap so gravity does not drop him.
A stick fly still works, teleport is the fast path when you already know the goal.
`tools/scripting/teleport_smoke.py` is the pattern.

## Fly

Cross a course with **Noclip**.
Gravity, collision, hits, and pits stay off, so the stick is the whole path.
Prefer `session.teleport` when the goal coordinates are known, use the stick for a short crawl or a watch loop.
Leave **Super Star** off unless the check is the star itself.
That cheat plays the star music and paints the rainbow.
`tools/scripting/noclip_alive.py` is the pattern.

Turn **Noclip** on after Mario is standing in the course.
A saved `noclip=1` in `nsmbu/sessions/NAME/settings.ini` starts the next launch already flying, before he spawns.
Write `noclip=0` and `superStar=0` in that file before `session.open` when this session flew last time.
Prefer `session.settings(cheatsEnabled=True, noclip=True, superStar=False)` so Settings never flashes on screen.
Turn on **Infinite time** when the path is longer than the course timer.

Positive `x` on `session.stick` is right and positive `y` is up.
Read `status().player` after the hold and hold again until `x` or `y` has reached the goal.
`actors()` omits that player.
A directed open can keep `scene=Map` and player `z` at 3000 while he is already on the floor.
He is standing when `abs(x) > 50` and `y < -200`.
The course is still up when `session.exchange({"cmd": "status"})` reports `area` and `course`.
Turn **Noclip** off when a later check needs gravity or damage.

`session.screenshot` writes a PNG and returns the path.
With no path, the file is `game-shot-NAME.png` under the system temp `nsmbu-recomp` directory.
`session.log` returns the newest lines.
`tag` keeps lines that contain that log tag.
`lines` defaults to 40.
`session.picture` writes one TV frame to each path.
`session.ui` returns overlay, menu, and button rows.
A selected row starts with `*`.
`session.overlay` returns the settings state and one row for each control in the last drawn frame.
`tab` is the open tab id.
Each item has `name`, `id`, the normalized rect, and `checked` when it is a toggle.
`session.overlay_open(tab)` opens Settings and selects that tab.
`session.overlay_close()` closes it.
`session.overlay_click(name)` clicks a control by its visible name.
It retries while the overlay or a tab is still drawing.
`session.overlay_click(x=..., y=...)` clicks a point in the TV window from 0 to 1.
The click holds the button one frame, then releases it.
`session.actors` returns one actor on each line.
`session.status` returns an object with `frame`, `step`, `scene`, `course`, `map`, `pack`, and `player`.
That object drops map fields.
`session.exchange({"cmd": "status"})` returns `node_name`, `map_lock`, `map_x`, `node_x`, and `map_players`.
File reads use the builtin `open`.
Saved map-exit scripts are `tools/scripting/map_exit_walk.py` and `tools/scripting/map_exit_open.py`.
Run the walk script first.
Wait until that game is closed.
Then run the open script.

```bash
nsmbu-agent -s exitmatch script run map_exit_walk.py
nsmbu-agent -s exitmatch script run map_exit_open.py
```

Both quit from the pause menu.
Plus is pressed once.
The stick moves onto Quit.
The map prompt starts on Cancel, and Right selects OK.
`session.leave()` skips that menu.
Each script calls `session = nsmbu.session("exitmatch")`.
The notes are in `docs/developer/commands.md`.

A call that fails raises `nsmbu.GameError`.
An uncaught error exits non-zero.
Rebuild the debug game after this listener changes.
The log line `[scripting]` names the URL.
The listener is local to this machine.
It is not built for Windows.
