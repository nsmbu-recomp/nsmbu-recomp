---
name: sync-recomp-issues
description: "File a RecompLauncher player-reports zip as GitHub issues. Titles start with [RL-<id>] and an existing title with that token is skipped. Use when uploading player reports, syncing a launcher issues zip, or running /sync-recomp-issues."
---

# Sync RecompLauncher reports

File the zip by running:

```bash
python3 tools/issues/sync_recomp.py "<zip-or-folder>"
```

The script reads `reports.json` from that zip or folder.
It does not write `issues/reports`.
Delete `issues/reports` when that folder is still on disk. It is a local export, and it is gitignored.

Each filed title starts with `[RL-<id>]`. `<id>` is the launcher report number.
The script loads every issue title, open and closed, before it creates anything.
A title that already contains that token is skipped.
The same id twice in one zip is skipped after the first.
When the title list comes back truncated, the script creates nothing.

`Won't run` and `Has problems` for this game are filed.
`Plays great`, another game, a filled `fixedIn`, or a set-aside reason is skipped.
A log that fits is pasted into the issue body. A larger log is a secret gist linked from the issue. `gh` `--attach` accepts images and video, so it is not used for these logs.

Done when the script exits 0 and its output names each created issue URL and each skipped report.
Then run `just issues` so `issues/github/` matches GitHub.
