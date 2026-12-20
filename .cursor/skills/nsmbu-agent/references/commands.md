# Commands

`nsmbu-agent --help` lists every command group.
`schema RESOURCE ACTION --json` is the machine-readable contract for one command.
This page holds the gotchas that `--help` does not list.

Place global options before the command.
`-s NAME` is required on every live call.
`--json` writes one envelope on stdout.
Diagnostics stay on stderr.
`--fields a,b` projects keys on `status get`, `session list`, and `actors list`.

Exit codes: `0` ok, `1` game, `2` usage, `4` not found, `5` conflict.

A command `--help` page prints that command's usage and exits 0.
`schema RESOURCE ACTION --json` is the machine-readable contract for the same command.

## Session

`session start` attaches when that listener is already up.
`session start --open PACK` is a launch argument.
`--area` and `--entrance` go with that launch.
`session start --dry-run` prints the launch plan and does not start the game.
`session status` reports whether this name is live.
`session list` lists known sessions and URL files.
`session stop` quits only that name.
A second `session stop` is safe when that session is already gone.

Save, log, and attach rules are in `sessions.md`.

## Game

`status get` returns the full snapshot.
Without `--json`, the reply is the short status line.
The JSON still carries `area`, `node_name`, `map_x`, `banner`, and `course_file`.
Read `scene`, `course`, and `map` before you judge a screenshot.

Named waits are in `waits.md`.

`place goto PLACE` moves a live session.
Pass `--area` and `--entrance` when the pack has more than one area file.
`place leave` leaves the current course or map flow.
`place reload` leaves and re-enters the current pack.
`place soft-reload` reloads and restores the player pose.
`--inplace` keeps CourseTask and injects the course file.
`--no-wait` returns before the reload wait.

`ui get` reads focus and menu state.
A selected row starts with `*`.

`actors list` lists actors near the player.
`--limit` and `--radius` narrow that list.
`actors profile ID` looks up one profile id and does not need a live session.

`log get` returns recent lines.
`--tag TAG` keeps lines that contain that tag.
`--lines N` defaults to 40.
A tagged `log get` can return empty while `nsmbu/sessions/NAME/logs/nsmbu.log` still has those tags.
Read that file when the tagged reply is empty.

`debug dump` writes `logs/debug.txt`, the same as pressing L.

`boss demo` reads or sets FinalKoopa BattleEd demo fields.
`--phase` and `--skip-land` change those fields.

`exchange send JSON` sends one raw listener command.
Use a named command when one already covers the call.

## Input

`pad press BUTTON` holds a face or shoulder button.
`frames` defaults to 20.
Button names: `A` `B` `X` `Y` `L` `R` `ZL` `ZR` `Plus` `Minus` `Home` `Up` `Down` `Left` `Right`.
A hex value is also accepted.

`pad stick X Y` holds the left stick.
`pad rstick X Y` holds the right stick.
`X` and `Y` run from -1 to 1.
Positive `x` is right and positive `y` is up.

`pad press`, `pad stick`, and `pad rstick` take `--player N`.
The default is 1.

`pad touch X Y` touches the GamePad screen.
`X` and `Y` run from 0 to 1.

Players are numbered 1 through 4.
Mario is 1.
`player connect N` and `player disconnect N` accept 2 through 4.
They attach a virtual pad the game can assign.
`--join` holds Plus so the character joins in a course.
`player list` reports connected, scripting, and name state for each slot.

## Player

`player teleport X Y` snaps player 1 to those world coordinates.
Omit `Z` to keep the current height.
The values match `status().player`.
The call raises when there is no player actor yet.
Use `py` and `nsmbu.teleport(..., player=N)` for players 2 through 4.

`player damage PROFILE` zeros a boss life value and starts the battle-end demo.

## Capture

`screenshot take` writes a TV PNG.
With no path, the file is `game-shot-NAME.png` under the system temp `nsmbu-recomp` directory.
The CLI capture has no GamePad flag.
For a GamePad PNG, run `py` and call `nsmbu.screenshot(path, drc=True)`.

`picture take PATH...` writes one render capture to each path.

## Overlay

`settings set KEY=VALUE...` writes settings keys without opening the overlay.
Use this for live cheats such as `noclip=1`.
Boot-only keys such as `resScale` and `drcMode` must be in the session `settings.ini` before launch.

`overlay open TAB` opens Settings and selects that tab.
`overlay get` lists the controls from the last drawn frame.
`overlay click NAME` clicks a control by its visible name.
`overlay click --x N --y N` clicks a point in the TV window from 0 to 1.
`overlay close` closes Settings.
Use the overlay for one-shot controls such as `Yoshi by player 1`.

## Scripting

`script list` lists live files under `tools/scripting/`.
`script run FILE` runs one of those files on this session.
`py` binds `nsmbu` and runs a snippet, a catalog file, or a scratch file.
The file rules are in `py.md`.
The Python API is the `scripting` skill.
