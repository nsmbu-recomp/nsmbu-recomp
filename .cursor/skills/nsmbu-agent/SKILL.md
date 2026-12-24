---
name: nsmbu-agent
description: "Drive one named live NSMBU debug game with nsmbu-agent. Use when you start or stop a session, read status, press or stick, wait, open a course or map, click Settings, screenshot the TV or GamePad, teleport, fly with Noclip, or run a live py check."
---

# nsmbu-agent

Drive one live debug game from the command line or a live script.
The command is `nsmbu-agent`.
A multi-step check is a Python file that calls the bound `nsmbu` API.
The shared `nsmbu` library lives in `tools/cli/nsmbu`.
Run that file with `nsmbu-agent py -s NAME FILE`.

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

When you need a course token, a scene name, an overlay label, or another gameplay name, read [Names](references/names.md).

When you need start flags, save paths, or attach rules, read [Sessions](references/sessions.md).

## One-shot control

Use `nsmbu-agent` for a single start, status, pad, wait, screenshot, or stop.

```bash
nsmbu-agent -s play session start --open 1-1 --json
nsmbu-agent -s play status get --json
nsmbu-agent -s play wait course --pack 1-1 --json
nsmbu-agent -s play wait map --node W101 --json
nsmbu-agent -s play pad press A --json
nsmbu-agent -s play screenshot take --json
nsmbu-agent -s play session stop --json
```

`--json` writes one envelope on stdout.
Diagnostics stay on stderr.

`session start` attaches when that listener is already up.
`session stop` quits only that name.
A second `session stop` is safe when that session is already gone.
Prefer that named stop, and leave other live sessions running.

When you need a command that is not in this list, read [Commands](references/commands.md).
Then run `nsmbu-agent --help` or `nsmbu-agent schema RESOURCE ACTION --json`.

## Wait

Use a named wait for the usual goals.

```bash
nsmbu-agent -s play wait scene Title --json
nsmbu-agent -s play wait course --pack 1-1 --json
nsmbu-agent -s play wait map --node W101 --json
nsmbu-agent -s play wait player --json
nsmbu-agent -s play wait frames 90 --json
nsmbu-agent -s play wait overlay "Enable cheats" --checked 1 --json
```

A wait ends when the goal is met, the game freezes, the screen stops changing, or a registered fail fires.
Exit 0 means the goal happened.
Read status before you judge a screenshot.

When a wait times out, or a directed open stays on Map, read [Waits](references/waits.md).

## py

Run a catalog file or a scratch file with `py`.
`py` requires `-s NAME`.
The runner imports `nsmbu` and binds that session.
Catalog files live in `tools/scripting/`.
Which files belong there is in [py](references/py.md).

```bash
nsmbu-agent script list
nsmbu-agent py -s play checks/noclip_alive.py
nsmbu-agent py -s play /path/to/scratch.py
nsmbu-agent py -s play -c 'print(nsmbu.status())'
```

A snippet or file calls the module-level API:

```python
nsmbu.open("1-1").press("A")
print(nsmbu.status())
print(nsmbu.name())
```

Register death and wrong-pack fails in that file before the wait:

```python
nsmbu.fail_when(nsmbu.left_course, "mario died")
nsmbu.fail_when(nsmbu.left_pack("1-1"), "left 1-1")
nsmbu.watch(quiet=5)
```

Run a long command under `timeout`.
End the file on a named wait, or on `nsmbu.check`.

When you need `py` versus `script run`, stdin, catalog rules, or extra args, read [py](references/py.md).
When you need the Python call list, fly path, teleport, or overlay helpers, read [Python](references/python.md).

## Discovery

`nsmbu-agent --help` lists global options, command groups, examples, and exit codes.
`nsmbu-agent pad press --help` prints that command's usage and exits 0.
`nsmbu-agent schema RESOURCE ACTION --json` returns the machine-readable contract for one command.

This file is the workflow.
The command catalog, wait rules, session rules, name pages, `py` rules, and Python API live in `references/`.

The listener is not built for Windows.
