---
name: issues-triage
description: "Triage NSMBU GitHub issues. Translate a non-English report into English. Close duplicates, ask for gaps or a retest, ask for a Logs box when the attached log does not show the cause, set labels, mark an unreleased fix fixed in dev, and close a published fix. Use for /issues-triage."
---

# Issue triage

Triage one GitHub issue on this repo, then stop.
The next issue starts when the user asks.
Read the `pr-comments` skill before you post a comment.

`.github/workflows/issue-reply.yml` comments on each new issue.
The comment links `docs/reporting.md` and names the gaps on that page.
It adds `needs more info` when a gap is open.
That comment is the ask for those gaps.
Ask again only for a gap the comment missed.
Step 9 asks for a Logs box when the attached log does not show the cause and no comment names that box.
Remove `needs more info` when every gap in `docs/reporting.md` is closed.
Use the same rules as the checker that workflow runs.

List open issues with `gh issue list --state open`.
That list is not cached.
If `issues/<n>/issue.md` shows a closed issue, stop unless the workflow step says to close it.

## Cache

Read an issue from `issues/<n>/issue.md` and the files beside it. `issues/` is gitignored.
Refresh one issue with:

```bash
python3 tools/issues/cache_issue.py <n>
```

The script replaces `issue.md` and downloads each attachment from the body, a comment, or a linked gist into that same folder.
The script writes `issue.md` before it downloads attachments.
When the command exits with HTTP 400 on an attachment URL, read `issues/<n>/issue.md` and retry once.
A failed download does not invalidate `issue.md` when the GitHub issue state and comments are already up to date after your `gh` writes.
When two attachments share a name, the later file name starts with the attachment id.
Run it when `issue.md` is missing, and again after each `gh` write to that issue.
Then read `issue.md`.
The heading is the number and the title. `State` is open or closed. `Labels` is the comma-separated label list.
`Duplicate of` is the canonical issue number when this issue is a duplicate.
`## Body` is the description. `## Comments` lists each comment, with its URL on the next line.
A write step is done when `issue.md` shows the new label or comment.

## Replies

Draft each comment from the scenario in [example replies](references/example-replies.md) that matches the thread.
Show the full comment and wait for approval, as `AGENTS.md` requires, before every post.
A reply names what arrived, then gives the one next action.
Before an ask, check each gap against the current body and every comment.
The automated comment can name a gap that a later edit closed.
Check the log against the report before you diagnose.
Its first lines name the build, the game dump, and the device.
When those lines disagree with the form or a comment, quote them and ask for a log from the failing run.
Write down what a reporter's unclear or non-English comment says before you decide what it asks.
Translate it first, as in step 2.
Then say how you read it in the reply, so the reporter can correct you.
When a reply adds a new symptom, keep this issue on the first symptom.
Ask for a new issue for the next symptom, with its own steps and log.
When the user directs a close while gaps are open, the comment carries the full ask and how to reopen.
Close with the reason that fits the outcome: `completed` for a shipped fix, `duplicate` for a duplicate, `not planned` for missing data.

## One issue

1. Read the issue and the label list.
   Read `issues/<n>/issue.md`.
   Run the cache script when that file is missing.
   `gh label list`
   Done when `issue.md` has the body, the comments, and the current labels, and each attachment named there is a file in that directory.

2. If the title or the description is not English, translate both into English and leave a separate comment.
   IrishBruse only speaks English, so the title and the description on the issue are English.
   The description is the issue body.
   Translate the title and the reporter's prose.
   The English text says what the report says.
   Leave each `###` form heading as written.
   The issue-reply checker matches those English headings.
   Leave logs, code fences, URLs, version numbers, `[RL-...]` tokens, and file names as written.
   When the title and the reporter's prose are already English, this step is done.
   When a comment on the issue already says an AI translated the title and description, this step is done.
   Show the English title, the English body, and the full comment, and wait for approval, as `AGENTS.md` requires.
   Then `gh issue edit <n> --title <title> --body-file <file>` and `gh issue comment <n> --body-file <file>`.
   This comment is only the translation notice.
   Later steps post their own comments.
   Later steps in this run use the English title and description.

   ```md
   > [!NOTE]
   > 🤖 **<model> responding on behalf of the user**

   An AI translated this issue's title and description into English. IrishBruse only speaks English. The original text is still in the edit history.

   <The same sentences in the language the report was written in.>
   ```

   Done when the title and description are English and `issues/<n>/issue.md` shows this comment, or the issue was already English.

3. If another open issue reports the same defect, keep one issue and close the rest as duplicates.
   List open issues with `gh issue list --state open --limit 1000`.
   Read each likely match from `issues/<n>/`.
   Run the cache script when its `issue.md` is missing.
   Two reports are the same defect when they describe the same failure mode in the same place, not merely the same broad topic.
   The canonical issue is the one with the most actionable detail in the body, comments, and attachments.
   When an issue in the cluster has a title or description that is not English, run step 2 on it before you close it or keep it as canonical.
   Close every other issue in the cluster with `gh issue close <n> --duplicate-of <canonical>`.
   When you also post text on the duplicate, show the full comment and wait for approval, as `AGENTS.md` requires.
   Done when each duplicate's `issues/<n>/issue.md` shows it closed and names the canonical issue on `Duplicate of`.
   When the issue you are triaging was closed as a duplicate, stop.
   When the user asks to mark duplicates across open issues, run this step for every cluster before you stop.

4. Read the form that matches the report.
   Forms are `.github/ISSUE_TEMPLATE/1-in-game-bug.yml`, `2-setup-or-other-bug.yml`, and `3-feature-request.yml`.
   A required field is missing when it is empty, `_No response_`, or too vague to act on (no version, no platform, no course, no log).
   An attachment that carries the name with a GitHub suffix is the file it names: `nsmbu (1).log` and `nsmbu.1.log` are `nsmbu.log`.
   Count that field present and say so in the reply.
   Done when each required field is marked present or missing.

5. If the issue number is in a published `## [X.Y.Z]` block, follow the Issues heading in the release skill for that version.
   A published release is `gh release view vX.Y.Z` with `isDraft` false.
   `## [Unreleased]` and a heading with no such release are not this step.
   When `issue.md` shows `Reason: REOPENED` and the newest comment reports a failure, this step does not close the issue.
   Run step 8 or 9 for what that comment still lacks, remove `fixed in dev` when it names the earlier fix, and stop.
   Done when `issues/<n>/issue.md` shows the issue closed and `fixed in dev` absent.
   Stop.

6. If the report is already fixed on `main` and that fix is not in a published release, leave the issue open, add `fixed in dev` when it is missing, and post the fixed-in-dev comment when the issue does not already have one.
   Read `.cursor/skills/issues-triage/fixed-in-dev-comment.md`.
   The latest published release is `gh release list --exclude-pre-releases --limit 1`.
   The issue number is under `## [Unreleased]`, or under a `## [X.Y.Z]` heading newer than that release, or the user confirms the fix.
   When the issue already has `fixed in dev` and a fixed-in-dev comment (see that file - Skip), this step is done.
   Stop.
   When the label is missing, `gh issue edit <n> --add-label "fixed in dev"`.
   When the comment is missing, show the full comment and wait for approval, as `AGENTS.md` requires, then `gh issue comment`.
   Done when `issues/<n>/issue.md` shows the label and an open issue, and either the comment URL or the skip rule applies.
   Stop.

7. If a defect is more than two releases behind, ask for a retest on the latest release.
   The latest release is the first `## [x.y.z]` heading in `CHANGELOG.md`.
   Unreleased is not a release.
   The three newest of those headings are current enough.
   The fourth and older are more than two behind.
   A later comment that names a release replaces the version in the body.
   A version that matches no heading is not behind.
   This step runs for the in-game and setup forms.
   A feature request skips it.
   A comment that already asks for a retest on that same latest release ends this step.
   Ask them to retry on the latest release, say whether it still happens, and attach a new log from that run.
   For the log, use the path in the form and in `docs/reporting.md`.
   When the problem matches a row in the Extra logs table in `docs/reporting.md`, name that Logs box and ask for it the same way as step 9.
   When a required field is also missing, name it in this same comment.
   Ask for those fields instead of a save state (`slotN.bin`).
   Add `needs more info`.
   Show the full comment and wait for approval, as `AGENTS.md` requires, then post with `gh issue comment`.
   Done when the user has approved, GitHub returns the comment URL, and `issues/<n>/issue.md` shows the label.

8. If a required field is missing, and step 7 did not post, ask only for those fields and add `needs more info`.
   Name each field.
   For a log, use the path in the form and in `docs/reporting.md`.
   When the problem matches a row in the Extra logs table in `docs/reporting.md`, name that Logs box and ask for it the same way as step 9.
   Ask for those fields instead of a save state (`slotN.bin`).
   Show the full comment and wait for approval, as `AGENTS.md` requires, then post with `gh issue comment`.
   Done when the user has approved, GitHub returns the comment URL, and `issues/<n>/issue.md` shows the label.

9. If an attached log does not show the cause, ask for the matching Logs box.
   This step runs when steps 7 and 8 did not post.
   Read the attached log and any log text in the comments.
   Match the report to one row in the Extra logs table in `docs/reporting.md`.
   The log does not show the cause when that box is off.
   The box is on when the log contains `[log] <Box> on` for that box name: Performance, Graphics, Input, Audio, or Stalls.
   A comment that already tells them to turn on that box ends this step.
   Ask them to open Settings, then the Debug tab, then Logs, turn that box on, play until the problem happens, turn the box off, and attach the new `nsmbu.log`.
   Use the log path in the form and in `docs/reporting.md`.
   On Android, name **Share log**.
   These logs slow the game and the file grows quickly.
   Add `needs more info`.
   Show the full comment and wait for approval, as `AGENTS.md` requires, then post with `gh issue comment`.
   Done when the user has approved, GitHub returns the comment URL, and `issues/<n>/issue.md` shows the label.
   When the box is already on, or no Extra logs row matches, this step is done.

10. If the issue has `needs more info`, and steps 7, 8, and 9 did not post an ask this run, check whether any gap is still open.
   Gaps are the **Common gaps** table in `docs/reporting.md`.
   Read the body and every comment for fields, logs, versions, and attachments a later reply added.
   To mirror the Action, merge anything a comment adds into the body text you check, then run the checker that workflow runs:

   ```bash
   python3 .github/scripts/issue_reply.py <event.json> CHANGELOG.md
   ```

   `<event.json>` is `{"issue": …}`.
   Take `title` from the heading of `issues/<n>/issue.md`, `body` from its Body section, and `labels` from its Labels line as `{"name": "<label>"}` objects.
   The checker matches the exact name `nsmbu.log`.
   When a renamed copy from step 4 closes the last gap, remove the label the same way.
   When the JSON has `"needs_more_info": false`, remove the label.
   `gh issue edit <n> --remove-label "needs more info"`
   Done when `issues/<n>/issue.md` shows the label gone, or a gap from step 7, 8, or 9 still requires it.

11. Add every other label from `gh label list` that the report is missing.
   Use the label names exactly as listed.
   `bug` for a defect, `enhancement` for a request, `documentation` for docs, `performance` for speed, `Mac/IOS` for macOS or iOS.
   Done when `issues/<n>/issue.md` shows those labels.

## No issue named

Run `gh issue list --state open --limit 1000`.
Triage the first issue that has a title or description that is not English (step 2), is an unclosed duplicate of another open issue (step 3), still has `needs more info` although the report is complete (step 10), has no type label, is missing a required field, has an attached log that does not show the cause (step 9), is a defect more than two releases behind (step 7), is in a published release and still open (step 5), or is fixed on main without `fixed in dev` (step 6).
Read each candidate from `issues/<n>/` before you decide.
Run the cache script when its `issue.md` is missing.
Done when that issue is updated.

## Afterward

Give the issue URL, the labels on it, and the comment URL when you posted one.
Name the next issue that still needs triage, and wait.
