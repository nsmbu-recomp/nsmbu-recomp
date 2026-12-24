---
name: issues
description: "Read one NSMBU GitHub issue and draft labels, comments, or a close. Use when the user pastes a GitHub issue URL, a #number, or an issue number. Show each comment and wait for approval."
---

# Issues

Handle each GitHub issue the user pasted.
Follow [Issue rules](references/rules.md).
Show the full comment and wait for approval before every `gh issue comment`, title or body edit, label change, or close.
When the user also asked to investigate or fix the report, do that work after the read.
A paste with no other ask stops after the issue report.

## Step 1 - Read

Take the issue number from each pasted URL, `#n`, or bare number.
Read that issue with the command in the rules.
When the paste names no number, ask for the issue.
Done when each pasted issue has a view with body, comments, and labels, and any attachment you need is on disk.

## Step 2 - Apply

Apply the first matching rule from the rules.
Draft each comment from [Example replies](references/replies.md) or [Fixed in dev](references/fixed-in-dev.md).
Show the English title and body when you translate, and show every comment, then wait.
Post, label, or close only after approval.
Re-read the issue after each write.
Done when the matching write shows on `gh issue view`, or the user has not approved yet.

## Step 3 - Report

Give the issue URL, what the report says, the labels, and each comment URL or draft still waiting.
When the user asked for more than the paste, continue that work.
Done when the report is in the reply.
