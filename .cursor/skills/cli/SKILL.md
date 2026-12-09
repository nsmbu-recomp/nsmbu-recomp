---
name: cli
description: "Drive the live NSMBU debug game from the shell. Use when you open the game, press a button, move a stick, read status, take a screenshot, or close the game."
---

# cli

The command is `python3 tools/run/cli.py`. `just cli` is the same command.
One debug game stays open across commands. `open` starts it with no audio. The TV window opens on the primary display and does not take focus. `close` quits it.

Run `status` after each action. Read `scene=`, `course=`, and `map=` on that line before you read a screenshot.

## Loop

```bash
python3 tools/run/cli.py open 1-1
python3 tools/run/cli.py status
python3 tools/run/cli.py screenshot shot.png
python3 tools/run/cli.py close
```

A course token such as `1-1` is a launch argument to `open`. Words after `open` go to `tools/run/launch.py`.
If the game is already open, `open` with extra arguments fails. Use `goto` to change place.

## Commands

```bash
python3 tools/run/cli.py status
python3 tools/run/cli.py press A --frames 20
python3 tools/run/cli.py stick 0 1 --frames 20
python3 tools/run/cli.py rstick 0 -1
python3 tools/run/cli.py screenshot shot.png
python3 tools/run/cli.py log --tag agent --lines 40
python3 tools/run/cli.py leave
python3 tools/run/cli.py goto 1-1
python3 tools/run/cli.py ui
python3 tools/run/cli.py actors --limit 16 --radius 400
python3 tools/run/cli.py picture a.png b.png
python3 tools/run/cli.py close
```

`press` takes a button name or a hex value. `--frames` defaults to 20.
Button names: `A` `B` `X` `Y` `L` `R` `ZL` `ZR` `Plus` `Minus` `Home` `Up` `Down` `Left` `Right`.
`stick` and `rstick` take `x` and `y` from -1 to 1.
`screenshot` writes a PNG and prints the path. With no path, the file is `cli-shot.png` under the system temp `nsmbu-recomp` directory.
`log` prints the newest lines. `--tag` keeps lines that contain that log tag. `--lines` defaults to 40.
`picture` writes one TV frame to each path.
`ui` prints overlay, menu, and button rows. A selected row starts with `*`.
`actors` prints one actor on each line.

`status` looks like this:

```text
frame=120 step=118 scene=CourseTask course=1 map=0 pack=1-1 player=(0, 0, 0)
```

A command that fails prints the error and exits non-zero.
Rebuild the debug game after this listener changes. The log line `[agent]` names the URL.
The listener is local to this machine. It is not built for Windows.
