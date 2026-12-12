---
name: scripting
description: "Drive the live NSMBU debug game from an inline Python script. Pass -s NAME on every command. Use when you open the game, press a button, move a stick, read status, take a screenshot, or close the game."
---

# scripting

Run one Python script against one debug game:

```bash
just scripting -s play - <<'PY'
open("1-1")
print(status())
screenshot("shot.png")
close()
PY
```

Pass `-s NAME` on every `just scripting` command. `NAME` is that game.
`just scripting -s NAME -c '...'` runs the same script on one line.
A path argument runs that file. `-` reads the script from stdin.
A just recipe calls the same command, for example `just scripting -s play -c 'close()'`.

Each name is its own process, save, and log. The save is `nsmbu/sessions/NAME/`. Each `open()` that starts the game copies `game/scripting-save/` (`common/rp_savedata.dat` and `user/rp_personal_savedata.dat`) into that directory before launch. `game/scripting-save/` is gitignored and the game does not write it. The TV window title ends with `[NAME]`.

```bash
just scripting -s map -c 'open(); print(status())'
just scripting -s course -c 'open("1-1"); print(status())'
just scripting -s map -c 'close()'
```

`open` starts the game with no audio when no game is listening. The TV window opens on the primary display and does not take focus. A course token such as `1-1` is a launch argument. Extra words go to `tools/run/launch.py`. If the game is already open, `open` with arguments fails. Call `goto` to change place.
If a listener is already up, `open()` with no arguments attaches to that process. A hidden scripted run is that process. `close()` it, then `open()` again, when you need the TV window.
`close` quits the game.

Read `status()` after each action. Read `scene`, `course`, and `map` before you read a screenshot. `print(status())` looks like:

```text
frame=120 step=118 scene=CourseTask course=1 map=0 pack=1-1 player=(0, 0, 0)
```

## Calls

```python
status()
press("A", frames=20)
stick(0, 1, frames=20)
rstick(0, -1)
screenshot("shot.png")
log(tag="agent", lines=40)
leave()
goto("1-1")
ui()
actors(limit=16, radius=400)
picture("a.png", "b.png")
close()
```

`press` takes a button name or a hex value. `frames` defaults to 20.
Button names: `A` `B` `X` `Y` `L` `R` `ZL` `ZR` `Plus` `Minus` `Home` `Up` `Down` `Left` `Right`.
`stick` and `rstick` take `x` and `y` from -1 to 1.
`screenshot` writes a PNG and returns the path. With no path, the file is `game-shot-NAME.png` under the system temp `nsmbu-recomp` directory.
`log` returns the newest lines. `tag` keeps lines that contain that log tag. `lines` defaults to 40.
`picture` writes one TV frame to each path.
`ui` returns overlay, menu, and button rows. A selected row starts with `*`.
`actors` returns one actor on each line.
`status` returns an object with `frame`, `step`, `scene`, `course`, `map`, `pack`, and `player`.
That object drops map fields. Post `{"cmd":"status"}` to the session URL for `node_name`, `map_lock`, `map_x`, `node_x`, and `map_players`.
`open` replaces the builtin in the script. Read files with `builtins.open`.
Saved map-exit scripts are `tools/scripting/map_exit_walk.py` and `tools/scripting/map_exit_open.py`.
Run the walk script first.
Wait until that game is closed.
Then run the open script.
Both quit from the pause menu.
Plus is pressed once. The stick moves onto Quit. The map prompt starts on Cancel, and Right selects OK.
`leave()` skips that menu.
The name after `-s` must match `SESSION` in the file. The notes are in `docs/developer/commands.md`.

A call that fails raises `GameError`. An uncaught error exits non-zero.
Rebuild the debug game after this listener changes. The log line `[agent]` names the URL.
The listener is local to this machine. It is not built for Windows.

For a delegated live check, launch the **`game-verify`** subagent with the Task tool (`subagent_type` `game-verify`).
Pass the goal and pass criteria in the prompt instead of driving a long script in the parent turn.
