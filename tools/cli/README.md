# nsmbu-agent CLI

One-shot command-line control for a live NSMBU **debug** build.
Each `-s NAME` session is its own process, save, and log.
The listener is not built for Windows.

## Install

From the repo root:

```bash
just install-agent
```

That writes `nsmbu-agent` to `~/.local/bin` (or `--prefix` / `install_agent.py --prefix DIR`).
Keep that directory on `PATH`.
If the shell cannot find the command, run `just install-agent` again from the repo root.

## Usage

Pass `-s NAME` on every call that talks to a running game.
`--json` prints one envelope on stdout; diagnostics stay on stderr.
`--fields a,b` projects keys on `status get`, `session list`, and `actors list`.

```bash
nsmbu-agent -s play session start --open 1-1 --json
nsmbu-agent -s play status get --json
nsmbu-agent -s play wait course --pack 1-1 --json
nsmbu-agent -s play wait map --node W101 --json
nsmbu-agent -s play pad press A --json
nsmbu-agent -s play pad touch 0.5 0.5 --json
nsmbu-agent -s play debug dump --json
nsmbu-agent -s play place reload --json
nsmbu-agent actors profile 467 --json
nsmbu-agent -s play player connect 2 --join --json
nsmbu-agent -s play pad press A --player 2 --json
nsmbu-agent -s play player list --json
nsmbu-agent -s play player disconnect 2 --json
nsmbu-agent -s play screenshot take --json
nsmbu-agent -s play session stop --json
```

Players are numbered 1–4 (Mario is 1).
`player connect` and `player disconnect` only accept 2–4.
They attach a virtual Pro Controller the game can assign.
`--join` presses + once so the character joins in a course.
`pad press`, `pad stick`, and `pad rstick` take `--player` (default 1).

Exit codes: `0` ok, `1` game, `2` usage, `4` not found, `5` conflict.

Discovery:

```bash
nsmbu-agent --help
nsmbu-agent schema session start --json
```

Agent workflow lives in [.cursor/skills/nsmbu-agent/SKILL.md](../../.cursor/skills/nsmbu-agent/SKILL.md), not in a CLI subcommand.

While a session listener is active, `nsmbu.log` gets sparse **`[status]`** lines when the scene, level pack, map/course flags, overlay, or menu cursor change (`log get --tag status`).
Set `NSMBU_STATUS_LOG=1` to force the same logging without the listener.

`py` runs a catalog file, a scratch file, or a short snippet.
`py` requires `-s NAME`.
Keep `tools/scripting/` for golden repros and e2e checks.

```bash
nsmbu-agent script list
nsmbu-agent py -s play checks/noclip_alive.py
nsmbu-agent py -s play -c 'print(nsmbu.status())'
```

## Layout

| Path | Role |
| --- | --- |
| `nsmbu_agent.py` | Entry script |
| `install_agent.py` | PATH installer (`just install-agent`) |
| `nsmbu/` | Shared live-game library used by the CLI and by `tools/scripting` files |
| `agent/main.py` | Argument parsing and dispatch |
| `agent/live.py` | HTTP calls to the debug scripting listener |
| `agent/scripting.py` | `script run`, `script list`, and `py` |
| `agent/schema.py` | `schema` command metadata |
| `test_nsmbu_agent.py` | Golden CLI checks (no live game required) |

## Docs

- Workflow and examples: [.cursor/skills/nsmbu-agent/SKILL.md](../../.cursor/skills/nsmbu-agent/SKILL.md)
- Build, launch, and scripting overview: [docs/developer/commands.md](../../docs/developer/commands.md)
- Multi-step scripts: [.cursor/skills/nsmbu-agent/SKILL.md](../../.cursor/skills/nsmbu-agent/SKILL.md)

## Check

```bash
python3 tools/cli/test_nsmbu_agent.py
```

After install, `nsmbu-agent --help` and `nsmbu-agent schema session start --json` should work from `PATH`.
