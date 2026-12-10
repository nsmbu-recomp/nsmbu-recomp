---
name: sync-recomp-issues
description: "File a RecompLauncher player-reports zip as GitHub issues. Translate a non-English note before the issue is created. Titles start with [RL-<id>] and an existing title with that token is skipped. Use when uploading player reports, syncing a launcher issues zip, or running /sync-recomp-issues."
---

# Sync RecompLauncher reports

Translate each report note that is not English into English before you create the issue.
The English note says what the report says.
Leave logs, code, URLs, version numbers, `[RL-...]` tokens, and file names as written.
A note that is already English stays as written.

Copy the zip or folder to a temporary directory.
That copy is not `issues/reports`.
Replace each non-English `note` in `reports.json` with the English text.
Run the script on that directory:

```bash
python3 tools/issues/sync_recomp.py "<zip-or-folder>"
```

The script reads `reports.json` from that zip or folder.
It builds the title and the What happens section from `note`.
It does not write `issues/reports`.
Delete `issues/reports` when that folder is still on disk. It is a local export, and it is gitignored.
Delete the temporary copy when the script finishes.

Each filed title starts with `[RL-<id>]`. `<id>` is the launcher report number.
The script loads every issue title, open and closed, before it creates anything.
A title that already contains that token is skipped.
The same id twice in one zip is skipped after the first.
When the title list comes back truncated, the script creates nothing.

`Won't run` and `Has problems` for this game are filed.
`Plays great`, another game, a filled `fixedIn`, or a set-aside reason is skipped.
A log that fits is pasted into the issue body. A larger log is a secret gist linked from the issue. `gh` `--attach` accepts images and video, so it is not used for these logs.

After the script creates an issue from a translated note, post this comment in the same run.
Quote the original note under the sentences.
Use the verified model name in the note callout.

```md
> [!NOTE]
> 🤖 **<model> responding on behalf of the user**

An AI translated this issue's title and description into English. IrishBruse only speaks English. The original text is below.

<The same sentences in the language the report was written in.>

<original note>
```

Cache each created issue after its GitHub writes are done.
For a translated note, post the comment first.

```bash
python3 tools/issues/cache_issue.py <n>
```

The command writes `issues/<n>/issue.md`. That folder is gitignored.

Done when the script exits 0, its output names each created issue URL and each skipped report, each translated issue has this comment URL, and each created issue has `issues/<n>/issue.md` showing the filed title. A translated issue's file also shows the translation comment.
