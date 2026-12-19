# Sessions

Each `-s NAME` is its own process, save, and log.
`--session NAME` is the same flag.
Names match `[A-Za-z0-9][A-Za-z0-9._-]{0,31}`.
Leave other live sessions alone.

The listener is not built for Windows.
A Windows debug build logs that the listener is not implemented.

## Start and attach

`session start` with no `--open` attaches when that listener is already up.
When nothing is listening, it starts a muted debug game and waits for the listener.

`session start --open PACK` is a launch argument.
`--area N` picks `courseN.bin`.
`--entrance N` picks a NextGoto id.
`area` alone is invalid.
`entrance` without `area` uses `course1.bin`.

If that game is already open, `session start` with `--open` fails.
Use `place goto` to change place on a live session.

`session start --dry-run` prints the launch plan and does not start the game.

`session status` reports whether this name is live.
`session list` lists known sessions and URL files.
`session list` does not need a live game.

## Save and log

The save is `nsmbu/sessions/NAME/`.
Each start that launches the game copies `game/scripting-save/` into that directory first.
`game/scripting-save/` is gitignored and the game does not write it.

The log is `nsmbu/sessions/NAME/logs/nsmbu.log`.
The TV window title ends with `[NAME]`.
The listener URL file is `scripting-NAME.url` under the system temp `nsmbu-recomp` directory.

While the listener is up, the game writes `[status]` lines to `nsmbu.log` only when scene, pack, map or course flags, overlay, or pause-menu focus change.
Set `NSMBU_STATUS_LOG=1` to keep those lines without a listener.

## Stop

`session stop` quits only that name.
A second `session stop` is safe when that session is already gone.
Prefer that named stop, and leave other live sessions running.
A pattern kill on the game binary hits every NSMBU process on the machine.

After `session stop`, the next `session start` starts a new process and copies the save again.
The game process stays up until you stop it.
Leave the game open between commands on the same `-s`.
