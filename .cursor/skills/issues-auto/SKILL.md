---
name: issues-auto
description: Scan open GitHub issues and close, label, or comment without waiting for approval.
disable-model-invocation: true
---

# Issues auto

Scan every open issue on this repo and write GitHub updates in the same run.
Invoking this skill is approval to comment, label, edit, and close.
Post each write at once.
Read the issue rules, example replies, and fixed-in-dev comment in the `issues` skill.

## Step 1 - Scan

List open issues, labels, and the latest published release:

```bash
gh issue list --state open --limit 1000 --json number,title,labels
gh label list
gh release list --exclude-pre-releases --limit 1
```

Read `CHANGELOG.md`.
A published version is a `## [X.Y.Z]` heading whose GitHub Release `vX.Y.Z` exists and is not a draft (`gh release view vX.Y.Z --json isDraft`).
`## [Unreleased]` and a version with no such release are unreleased.

Done when you have the open issue list, the label names, the latest published release, and the changelog headings.

## Step 2 - Act

Walk the open issues from lowest number to highest.
Read each one with the command in the issue rules.
Apply the first matching rule, write it, then `gh issue view` again to confirm.
Then continue to the next issue.
Leave an issue unchanged when no rule matches.

Done when every open issue from step 1 has been read and each matching write shows on `gh issue view`.

## Step 3 - Report

List each issue URL and what changed: closed, labeled, commented, translated, or left as it was.
Done when the list covers every issue from step 1.
