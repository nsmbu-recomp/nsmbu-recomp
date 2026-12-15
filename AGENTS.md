# NSMBU native port

## Rules

- Never commit any game files to the repo they must always be gitignored.
- A live game session is one debug process. Write the check as a file in `tools/scripting/` that imports `nsmbu`, and leave that file for the next run. Pass `-s NAME` on each run so the next script uses that game. The `scripting` skill has the rule.
- Read the `scripting` skill before a live script.
- For automated headless checks, add or run a script under `tools/scripting/` (for exit-at-frame env boots, use `headless_boot.py`; see `docs/developer/automation.md`).
- Before a live check or a decompile, read the debug skill.
- File a RecompLauncher player-reports zip with the sync-recomp-issues skill. Do not store those reports under `issues/reports`.
- Add an `NSMBU_*` name only as a row in `runtime/src/core/env.h`. Give a flag a Debug label. Read the name through `env::Var`.
- When you refresh `tools/shadercache/courses.nsht`, follow `docs/developer/shader-tour.md`.

## Versions

The port supports every version the README marks Supported or Partially Supported.
USA 1.3.0 is the canonical build, and addresses in the repo are for that build.
The other builds use the maps in `docs/developer/builds.md`.

When a change touches guest addresses, hook bodies, title ids, title versions, region-specific files, or combo-pack data, check that change on each supported version it can affect before you finish.
A change that stays in host code and does not read those is the same on every version.
If a dump is not on this machine, say which versions you could not run.

## Changelog

Read the changelog skill before you add or edit a note in `CHANGELOG.md`.
Record a change a player can see.
When a change fixes a tracked issue, include its number (for example `#123`).
Version blocks through 0.13.3 stay as they shipped.

## GitHub comments

Show the full comment to the user.
Post it only after the user approves that text.
The sync-recomp-issues translation notice is posted in that same run. It does not wait for a separate approval.
When a fix is on `main` but not shipped, follow `.cursor/skills/issues-triage/fixed-in-dev-comment.md` (label **fixed in dev**, issue stays open).
