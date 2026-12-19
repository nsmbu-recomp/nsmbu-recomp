---
name: nsmbu-agent
description: "Drive one named live NSMBU debug game with nsmbu-agent. Use for session start, status, pad, wait, screenshot, or py. Pass -s NAME and stop only that session. Name places from docs/game/."
---

# nsmbu-agent

Drive one live debug game from the command line.
The command is `nsmbu-agent`.

## Install

From the repo root, run:

```bash
just install-agent
```

That writes `nsmbu-agent` to `~/.local/bin`.
Keep `~/.local/bin` on `PATH`.
If the shell cannot find `nsmbu-agent`, run `just install-agent` and retry.

Pass `-s NAME` on every live call.
`--session NAME` is the same flag.
Each name is its own process, save, and log.
Leave other live sessions alone.

Read `docs/game/README.md` before you invent a course token, a scene name, or an overlay label.

## One-shot control

Use `nsmbu-agent` for a single start, status, pad, wait, screenshot, or stop.

```bash
nsmbu-agent -s play session start --open 1-1 --json
nsmbu-agent -s play status get --json
nsmbu-agent -s play wait course --pack 1-1 --json
nsmbu-agent -s play wait map --node W101 --json
nsmbu-agent -s play wait player --json
nsmbu-agent -s play wait frames 90 --json
nsmbu-agent -s play wait overlay "Enable cheats" --checked 1 --json
nsmbu-agent -s play pad press A --json
nsmbu-agent -s play pad touch 0.5 0.5 --json
nsmbu-agent -s play debug dump --json
nsmbu-agent -s play place reload --json
nsmbu-agent actors profile 467 --json
nsmbu-agent -s play screenshot take --json
nsmbu-agent -s play session stop --json
```

`--json` writes one envelope on stdout.
Diagnostics stay on stderr.
`--fields frame,scene,pack,player` projects `status get`, `session list`, and `actors list`.

`session start` attaches when that listener is already up.
`session start --dry-run` prints the launch plan and does not start the game.
`session stop` quits only that name.
A second `session stop` is safe when that session is already gone.
Prefer that named stop, and leave other live sessions running.

## py

Write a multi-step check as a file in `tools/scripting/`.
Run that file with `py`.
`py` requires `-s NAME`.
The file must live in `tools/scripting/`.
The runner imports `nsmbu` and binds that session.
It does not inject a bare `open` name.
File reads still use the builtin `open`.

```bash
nsmbu-agent script list
nsmbu-agent py -s play checks/noclip_alive.py
nsmbu-agent py -s play -c 'print(nsmbu.status())'
```

A snippet or file calls the module-level API:

```python
nsmbu.open("1-1").press("A")
print(nsmbu.status())
print(nsmbu.name())
```

## Fail fast

A wait ends when the goal is met, the game freezes, the screen stops changing, or a registered fail fires.
`wait scene`, `wait course`, `wait map`, `wait player`, `wait frames`, and `wait overlay` use the same stall and no-progress timers as `nsmbu.wait`.
End a check on that wait, or on `nsmbu.check`.
Exit 0 means the goal happened.

Register death and wrong-pack fails in a multi-step file before the wait:

```python
nsmbu.fail_when(nsmbu.left_course, "mario died")
nsmbu.fail_when(nsmbu.left_pack("1-1"), "left 1-1")
nsmbu.watch(quiet=5)
```

Run a long command under `timeout`.
Read status before you judge a screenshot.

## Discovery

`nsmbu-agent --help` lists global options, command groups, examples, and exit codes.
`nsmbu-agent <group> <command> --help` describes one command.
`schema RESOURCE ACTION --json` returns the machine-readable contract for one command.

This file is the workflow skill.
Load the `nsmbu-agent` skill for that workflow.

## Status logs

While the scripting listener is up, the game writes **`[status]`** lines to `nsmbu.log` only when scene, pack, map/course flags, overlay, or pause-menu focus change.
Set `NSMBU_STATUS_LOG=1` to keep those lines without a listener.
Filter with `nsmbu-agent -s NAME log get --tag status`.
`nsmbu.pulse()` in a script prints the status line to the terminal only when it changes.

The listener is not built for Windows.
