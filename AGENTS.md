# NSMBU native port

## Rules

- Never commit any game files to the repo they must always be gitignored.
- When editing `decomp`, follow `decomp/AGENTS.md`.
  Leave `decomp` uncommitted for human review.
  Keep decomp notes out of the top-level `CHANGELOG.md`.
- Live game control is `nsmbu-agent` (nsmbu-agent and scripting skills).
  Drive live UI through that API.
  Never use direct mouse control.
- Keep `tools/scripting/` for golden repros and e2e checks.
  Put a one-off or variation inline or in tmp folder.
- Before you finish a change, run an automated script that can fail it.
  Read the log and each screenshot that script writes.

## Versions

The port supports every version the README marks Supported or Partially Supported.
USA 1.3.0 is the canonical build, and addresses in the repo are for that build.
The other builds use the maps in `docs/developer/builds.md`.

When a change touches guest addresses, hook bodies, title ids, title versions, region-specific files, or combo-pack data, check that change on each supported version it can affect before you finish.
A change that stays in host code and does not read those is the same on every version.
If a dump is not on this machine, say which versions you could not run.
