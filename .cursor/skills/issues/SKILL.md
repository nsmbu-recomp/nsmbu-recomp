---
name: issues
description: "Triage NSMBU GitHub issues. Ask for missing report details, add missing labels, and mark a fix on main that is not in a release as fixed in dev. Use when triaging an issue, asking for details, labeling an issue, marking fixed in dev, or running /issues."
---

# Issues

Triage GitHub issues on this repo. Read the `pr-comments` skill before you post a comment.

## One issue

1. Read the issue and the label list.
   `gh issue view <n> --comments` and `gh label list`.
   Done when you have the body, the comments, and the current labels.

2. Read the form that matches the report.
   Forms are `.github/ISSUE_TEMPLATE/1-in-game-bug.yml`, `2-setup-or-other-bug.yml`, and `3-feature-request.yml`.
   A required field is missing when it is empty, `_No response_`, or too vague to act on (no version, no platform, no course, no log).
   Done when each required field is marked present or missing.

3. If the report is already fixed on `main` and that fix is not in the latest release, add `fixed in dev` and leave the issue open.
   Confirm with `CHANGELOG.md` under `## [Unreleased]`, or with the user.
   The label is the whole update.
   `gh issue edit <n> --add-label "fixed in dev"`
   Done when the open issue shows that label. Stop.

4. If a required field is missing, ask only for those fields and add `needs more info`.
   Name each field. For a log, use the path in the form and the logs doc it links.
   Ask for those fields instead of a save state (`slotN.bin`).
   Show the full comment and wait for approval, as `AGENTS.md` requires, then post with `gh issue comment`.
   Done when the user has approved, GitHub returns the comment URL, and the label is on the issue.

5. Add every other label from `gh label list` that the report is missing.
   Use the label names exactly as listed. `bug` for a defect, `enhancement` for a request, `documentation` for docs, `performance` for speed, `Mac/IOS` for macOS or iOS.
   Done when `gh issue view <n> --json labels` shows them.

## No issue named

List open issues, then run the steps above for each issue that has no type label or is missing a required field.
Done when each of those issues has been updated.

## Afterward

Give the issue URL, the labels on it, and the comment URL when you posted one.
