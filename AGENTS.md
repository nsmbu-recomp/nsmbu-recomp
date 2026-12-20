# NSMBU native port

## Rules

- Never commit any game files to the repo they must always be gitignored.
- `decomp` is pure decomp only.
  No port `#if`, no `NSMBU_*` toggles, no `__has_include` of harness or guest-memory headers, and no `#define NSMBU_*` before includes.
  Verify, decomp-build glue, ctor shims, and import mocks live under `tools/verify/` and `tools/decomp_build/` (include-path overrides, `host_prefix.h`, `decomp_guest.h`, harness).
  Decompile agents must not add conditional compilation to dodge the harness; fix the external harness instead.
  Leave `decomp` uncommitted for human review.
  Follow `decomp/AGENTS.md` when editing that tree.
  Track each declared or decompiled piece in `decomp/CHANGELOG.md` under `## YYYY-MM-DD` (date-only, no versions).
  Update `decomp/docs/progress.md` on the same change.
  Keep decomp notes out of the top-level `CHANGELOG.md` (player-facing only).
- Keep `tools/scripting/` for golden repros and e2e checks.
  Put a one-off or variation in a scratch file (scripting skill).
  For exit-at-frame env boots, use `helpers/headless_boot.py`; see `docs/developer/automation.md`.
- One-shot live control uses `python3 tools/cli/nsmbu_agent.py` or `nsmbu-agent` after `just install-agent` (nsmbu-agent skill).
- Run a live script with `nsmbu-agent py -s NAME FILE`.
  The file calls the bound `nsmbu` API.
- Drive live UI through `nsmbu-agent` and the bound `nsmbu` API.
  Never use direct mouse control.
  If you need to click UI, edit the CLI and the scripting library so that click is supported.
- Quit a live scripted game with `nsmbu-agent py -s NAME checks/close.py`, `nsmbu.close()`, or `nsmbu-agent -s NAME session stop`; never `pkill` the binary (scripting skill).
- Before you finish a change, run an automated script that can fail it.
  Read the log and each screenshot that script writes.
  The `debug` skill is that loop.
- A long live check is a good fit for a subagent.
  The top-level agent decides whether to start one.

## Versions

The port supports every version the README marks Supported or Partially Supported.
USA 1.3.0 is the canonical build, and addresses in the repo are for that build.
The other builds use the maps in `docs/developer/builds.md`.

When a change touches guest addresses, hook bodies, title ids, title versions, region-specific files, or combo-pack data, check that change on each supported version it can affect before you finish.
A change that stays in host code and does not read those is the same on every version.
If a dump is not on this machine, say which versions you could not run.
