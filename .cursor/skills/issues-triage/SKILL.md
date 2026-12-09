---
name: issues-triage
description: "Triage NSMBU GitHub issues. Ask for missing details, a retest more than two releases behind, and missing labels. Mark an unreleased fix fixed in dev. Close a published fix, remove that label, and tell them to reopen if it still happens. Use for /issues-triage."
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

Open issues live in `issues/github/`. Run `just issues` before you read them, and again after each `gh` write.
Triage only after that command exits 0.
`issues/github/<n>/issue.md` is the issue: URL, state, author, labels, body, and comments.
`issues/github/index.md` is the open list.
A missing number folder after that refresh means the issue is closed. Stop.
A write step is done when `just issues` has run and that issue file shows the change.

## One issue

1. Read `issues/github/<n>/issue.md` and the label list.
   `gh label list`.
   Done when you have the body, the comments, and the current labels from the issue file.

2. Read the form that matches the report.
   Forms are `.github/ISSUE_TEMPLATE/1-in-game-bug.yml`, `2-setup-or-other-bug.yml`, and `3-feature-request.yml`.
   A required field is missing when it is empty, `_No response_`, or too vague to act on (no version, no platform, no course, no log).
   Done when each required field is marked present or missing.

3. If the issue number is in a published `## [X.Y.Z]` block, follow the Issues heading in the release skill for that version.
   A published release is `gh release view vX.Y.Z` with `isDraft` false.
   `## [Unreleased]` and a heading with no such release are not this step.
   Done when the issue file shows the issue closed and `fixed in dev` absent. Stop.

4. If the report is already fixed on `main` and that fix is not in a published release, make sure `fixed in dev` is on the issue and leave the issue open.
   The latest published release is `gh release list --exclude-pre-releases --limit 1`.
   The issue number is under `## [Unreleased]`, or under a `## [X.Y.Z]` heading newer than that release, or the user confirms the fix.
   When the issue already has `fixed in dev`, this step is done. Stop.
   When the label is missing, add it. The label is the whole update.
   `gh issue edit <n> --add-label "fixed in dev"`
   Done when the issue file shows that label. Stop.

5. If a defect is more than two releases behind, ask for a retest on the latest release.
   The latest release is the first `## [x.y.z]` heading in `CHANGELOG.md`. Unreleased is not a release.
   The three newest of those headings are current enough. The fourth and older are more than two behind.
   A later comment that names a release replaces the version in the body.
   A version that matches no heading is not behind.
   This step runs for the in-game and setup forms. A feature request skips it.
   A comment that already asks for a retest on that same latest release ends this step.
   Ask them to retry on the latest release, say whether it still happens, and attach a new log from that run.
   For the log, use the path in the form and in `docs/reporting.md`.
   When a required field is also missing, name it in this same comment.
   Ask for those fields instead of a save state (`slotN.bin`).
   Add `needs more info`.
   Show the full comment and wait for approval, as `AGENTS.md` requires, then post with `gh issue comment`.
   Done when the user has approved, GitHub returns the comment URL, and the issue file shows the label.

6. If a required field is missing, and step 5 did not post, ask only for those fields and add `needs more info`.
   Name each field. For a log, use the path in the form and in `docs/reporting.md`.
   Ask for those fields instead of a save state (`slotN.bin`).
   Show the full comment and wait for approval, as `AGENTS.md` requires, then post with `gh issue comment`.
   Done when the user has approved, GitHub returns the comment URL, and the issue file shows the label.

7. Add every other label from `gh label list` that the report is missing.
   Use the label names exactly as listed. `bug` for a defect, `enhancement` for a request, `documentation` for docs, `performance` for speed, `Mac/IOS` for macOS or iOS.
   Done when the issue file shows those labels.

## No issue named

Read `issues/github/index.md`.
Triage the first issue that has no type label, is missing a required field, is a defect more than two releases behind (step 5), is in a published release and still open (step 3), or is fixed on main without `fixed in dev` (step 4).
Done when that issue is updated.

## Afterward

Give the issue URL, the labels on it, and the comment URL when you posted one.
Name the next issue that still needs triage, and wait.
