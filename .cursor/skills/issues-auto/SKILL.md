---
name: issues-auto
description: Scan open GitHub issues and close, label, or comment without waiting for approval.
disable-model-invocation: true
---

# Issues auto

Scan every open issue on this repo and write GitHub updates in the same run.
Invoking this skill is approval to comment, label, and close.
Post each write at once.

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
Read each one:

```bash
gh issue view <n> --json number,title,state,stateReason,labels,body,comments,url
```

Apply the first matching rule, write it, then `gh issue view` again to confirm.
Then continue to the next issue.
Leave an issue unchanged when no rule matches.

1. Duplicate.
   Two open issues are the same defect when they report the same failure in the same place.
   Keep the issue with the most detail in the body, comments, and attachments.
   Close each other issue with `gh issue close <n> --duplicate-of <canonical>`.
   When the match is unclear, leave both open.

2. Published fix.
   The issue number is in a published `## [X.Y.Z]` block, and the newest comment does not report a new failure after a reopen.
   Post the published-fix comment unless a comment already asks the reporter to try that same version.
   Close with `gh issue close <n> --reason completed`.
   Remove `fixed in dev` when it is present.

3. Unreleased fix.
   The issue number is under `## [Unreleased]`, or under a `## [X.Y.Z]` heading that is not a published release.
   Add `fixed in dev` when it is missing.
   Post the unreleased-fix comment unless a comment already says the fix is on main and not in a release yet.
   Leave the issue open.

4. Gaps.
   Merge later comments into the body you check.
   Write `{"issue": {"title": ..., "body": ..., "labels": ...}}` from that view, then run:

   ```bash
   python3 .github/scripts/issue_reply.py <event.json> CHANGELOG.md
   ```

   When `"needs_more_info": true`, post the gaps comment unless a comment already asks for those same gaps, and add `needs more info`.
   When `"needs_more_info": false` and the label is present, remove `needs more info`.

5. Type labels.
   Add every missing label from `gh label list` that the report needs: `bug`, `enhancement`, `documentation`, `performance`, `Mac/IOS`.

Write comments to a temp file and post with `gh issue comment <n> --body-file <file>`.
Each comment is this callout, one blank line, and the body:

```md
> [!NOTE]
> 🤖 **Grok 4.7 responding on behalf of the user**
```

Published-fix body:

```md
This is fixed in <X.Y.Z>.
Please try that release.
Reopen this issue if it still happens, and attach a new log from that run.
```

Unreleased-fix body:

```md
This is fixed on main.
It is not in a release yet.
Please try the next release, or a build from current main.
If it still happens, comment here with a new log from that run.
```

Gaps body: name each gap the checker listed, and the log path from `docs/reporting.md`.
Ask for those files.
Leave save states out.

Done when every open issue from step 1 has been read and each matching write shows on `gh issue view`.

## Step 3 - Report

List each issue URL and what changed: closed, labeled, commented, or left as it was.
Done when the list covers every issue from step 1.
