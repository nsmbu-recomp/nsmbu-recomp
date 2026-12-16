---
name: scripting
description: "Drive the live NSMBU debug game from a file in tools/scripting/ that imports nsmbu. Pass -s NAME so the next script uses that same game. Use when you start the game, press a button, move a stick, read status, take a screenshot, or close the game. Name levels, scenes, and menus from docs/game/."
---

# scripting

Write each live check as a file in `tools/scripting/`, next to the `nsmbu/` package. Leave that file when the run finishes. Run an existing file when it already does this check. Name the file for the check.

## Gameplay names

Read `docs/game/README.md` before you invent a course token, a scene name, a power-up, or an overlay label.
That folder maps player language to the strings this API accepts.

| You are naming | Page |
| --- | --- |
| A level (`1-1`, Acorn Plains Way, `W101`) | `docs/game/world/levels.md` |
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
| `open`, `goto`, and `--open` | `docs/game/script/scripting.md` |

Pass `-s NAME` on the command. `--session NAME` is the same flag. The same `-s` on the next script uses that game. Each name is its own process, save, and log.

```bash
python tools/scripting/press_a.py -s play
python tools/scripting/status.py -s play
python tools/scripting/close.py -s play
```

```python
import nsmbu

nsmbu.open()
nsmbu.press("A")
print(nsmbu.status())
```

`-s NAME` is the game for that run, including when the file calls `nsmbu.session`. Importing `nsmbu` removes that flag from the arguments. With no `-s`, `nsmbu.session(NAME)` in the file selects the game.

## Stop

The game process stays up until you stop it.
Leave the game open between scripts on the same `-s`.
The last script calls `nsmbu.close()`, or you run `close.py` with that `-s`.
After `nsmbu.close()`, the next `nsmbu.open()` starts a new process and copies the save again.

A launch that waits on the game process sets `NSMBU_EXIT_AT_FRAME` before it starts, or runs under `timeout`.
`tools/run/launch.py` and the just recipes that call it wait on that process.
Every check is a file in `tools/scripting/` that imports `nsmbu`.
Headless exit-at-frame boots use `python3 tools/scripting/headless_boot.py NAME` or call `nsmbu.scripted_boot(name)` from your own script.
Set `NSMBU_EXIT_AT_FRAME` first.
That path copies `nsmbu/save` into a temp run dir and does not start the scripting listener.

The save is `nsmbu/sessions/NAME/`. Each `nsmbu.open()` that starts the game copies `game/scripting-save/` (`common/rp_savedata.dat` and `user/rp_personal_savedata.dat`) into that directory before launch. `game/scripting-save/` is gitignored and the game does not write it. The TV window title ends with `[NAME]`.

Quit a session that is already open with the saved close script:

```bash
python tools/scripting/close.py -s play
```

Open a game and print status with the saved status script. A course token boots that course. Omit the token to attach to a game that is already listening, or to boot to the title.

```bash
python tools/scripting/status.py -s play
python tools/scripting/status.py -s play 1-1
```

Wait until the status scene matches with the saved wait script. Omit the course token when that game is already listening.

```bash
python tools/scripting/wait_scene.py -s play Title
python tools/scripting/wait_scene.py -s play CourseTask 1-1
```

On these three scripts, the first argument is the session when the command omits `-s`.

`nsmbu.open` starts the game with no audio when no game is listening. The TV window opens on the primary display and does not take focus. A course token such as `1-1` is a launch argument. Extra words go to `tools/run/launch.py`. If the game is already open, `nsmbu.open` with arguments fails. Call `nsmbu.goto` to change place.
If a listener is already up, `nsmbu.open()` with no arguments attaches to that process. A hidden scripted run is that process. Call `nsmbu.close()`, then `nsmbu.open()` again, when you need the TV window.
`nsmbu.close` quits the game.

Read `nsmbu.status()` after each action. Read `scene`, `course`, and `map` before you read a screenshot. `print(nsmbu.status())` looks like:

```text
frame=120 step=118 scene=CourseTask course=1 map=0 pack=1-1 player=(0, 0, 0)
```

## Calls

```python
nsmbu.status()
nsmbu.press("A", frames=20)
nsmbu.stick(0, 1, frames=20)
nsmbu.rstick(0, -1)
nsmbu.screenshot("shot.png")
nsmbu.log(tag="scripting", lines=40)
nsmbu.leave()
nsmbu.goto("1-1")
nsmbu.ui()
nsmbu.actors(limit=16, radius=400)
nsmbu.profile_name(467)  # English name from actor_profiles.json
nsmbu.overlay()
nsmbu.overlay_open("cheats")
nsmbu.overlay_click("Yoshi by player 1")
nsmbu.overlay_close()
nsmbu.picture("a.png", "b.png")
nsmbu.close()
```

`nsmbu.press` takes a button name or a hex value. `frames` defaults to 20.
Button names: `A` `B` `X` `Y` `L` `R` `ZL` `ZR` `Plus` `Minus` `Home` `Up` `Down` `Left` `Right`.
`nsmbu.stick` and `nsmbu.rstick` take `x` and `y` from -1 to 1.
`nsmbu.screenshot` writes a PNG and returns the path. With no path, the file is `game-shot-NAME.png` under the system temp `nsmbu-recomp` directory.
`nsmbu.log` returns the newest lines. `tag` keeps lines that contain that log tag. `lines` defaults to 40.
`nsmbu.picture` writes one TV frame to each path.
`nsmbu.ui` returns overlay, menu, and button rows. A selected row starts with `*`.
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
`nsmbu.status` returns an object with `frame`, `step`, `scene`, `course`, `map`, `pack`, and `player`.
That object drops map fields. `nsmbu.exchange({"cmd": "status"})` returns `node_name`, `map_lock`, `map_x`, `node_x`, and `map_players`.
File reads use the builtin `open`.
Saved map-exit scripts are `tools/scripting/map_exit_walk.py` and `tools/scripting/map_exit_open.py`.
Run the walk script first.
Wait until that game is closed.
Then run the open script.

```bash
python tools/scripting/map_exit_walk.py
python tools/scripting/map_exit_open.py
```

Both quit from the pause menu.
Plus is pressed once. The stick moves onto Quit. The map prompt starts on Cancel, and Right selects OK.
`nsmbu.leave()` skips that menu.
Each script calls `nsmbu.session("exitmatch")`. The notes are in `docs/developer/commands.md`.

A call that fails raises `nsmbu.GameError`. An uncaught error exits non-zero.
Rebuild the debug game after this listener changes. The log line `[scripting]` names the URL.
The listener is local to this machine. It is not built for Windows.

For a delegated live check, launch the **`game-verify`** subagent with the Task tool (`subagent_type` `game-verify`).
Pass the goal and pass criteria in the prompt instead of driving a long script in the parent turn.
