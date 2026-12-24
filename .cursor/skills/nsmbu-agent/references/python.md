# Python

A multi-step check is a Python file that calls the bound `nsmbu` API.
The shared library lives in `tools/cli/nsmbu`.
Run the file with `nsmbu-agent py -s NAME FILE`.
`nsmbu.name()` is that session name.
File reads use the builtin `open`.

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

`nsmbu.open` starts the game with no audio when no game is listening.
The TV window opens on the primary display and does not take focus.
A course token such as `1-1` is a launch argument.
Extra words go to `tools/run/launch.py`.
If the game is already open, `nsmbu.open` with arguments fails.
Call `nsmbu.goto` to change place.
If a listener is already up, `nsmbu.open()` with no arguments attaches to that process.
Call `nsmbu.close()`, then `nsmbu.open()` again, when you need the TV window.
`nsmbu.close` quits the game.

Read `nsmbu.status()` after each action.
Read `scene`, `course`, and `map` before you read a screenshot.
`print(nsmbu.status())` looks like:

```text
frame=120 step=118 scene=CourseTask course=1 map=0 pack=1-1 player=(0, 0, 0)
```

A call that fails raises `nsmbu.GameError`.
An uncaught error exits non-zero.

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

`nsmbu.settings` and `nsmbu.setting` write `settings.ini` keys and apply live cheats without opening Settings.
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
Positive `x` is right and positive `y` is up.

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

## Teleport

`nsmbu.teleport(x, y, z=None, player=1)` snaps that player to those world coordinates.
Players are numbered 1 through 4.
Omit `z` to keep the current height.
The values match `status().player` for player 1.
Raise when there is no player actor yet.
Turn **Noclip** on before a mid-air snap so gravity does not drop him.
A stick fly still works.
Teleport is the fast path when you already know the goal.
`tools/scripting/checks/teleport_smoke.py` is the pattern.

## Fly

Cross a course with **Noclip**.
Gravity, collision, hits, and pits stay off, so the stick is the whole path.
Prefer `nsmbu.teleport` when the goal coordinates are known.
Use the stick for a short crawl or a watch loop.
Leave **Super Star** off unless the check is the star itself.
That cheat plays the star music and paints the rainbow.
`tools/scripting/checks/noclip_alive.py` is the pattern.

Turn **Noclip** on after Mario is standing in the course.
A saved `noclip=1` in `nsmbu/sessions/NAME/settings.ini` starts the next launch already flying, before he spawns.
Call `nsmbu.clear_boot_cheats()` before `nsmbu.open` when this session flew last time.
Prefer `nsmbu.fly_cheats()` so Settings never flashes on screen.
Turn on **Infinite time** when the path is longer than the course timer.

Read `status().player` after the hold and hold again until `x` or `y` has reached the goal.
`actors()` omits that player.
A directed open can keep `scene=Map` and player `z` at 3000 while he is already on the floor.
He is standing when `abs(x) > 50` and `y < -200`.
`nsmbu.wait_course` waits for that pose, and for `area` and `course` on `status()`.
Turn **Noclip** off when a later check needs gravity or damage.

## Map exit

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

Rebuild the debug game after this listener changes.
The log line `[scripting]` names the URL.
The listener is local to this machine.
It is not built for Windows.
