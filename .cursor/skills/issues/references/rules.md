# Issue rules

Read one issue with:

```bash
gh issue view <n> --json number,title,state,stateReason,labels,body,comments,url,updatedAt
```

`labels` is a list of `{"name": "…"}` objects.
When `stateReason` is `DUPLICATE`, read the canonical number with:

```bash
gh api graphql -f query='query { repository(owner:"nsmbu-recomp", name:"nsmbu-recomp") { issue(number:<n>) { duplicateOf { number } } } }'
```

Download an attached log or image from the body or a comment (`curl -fsSL -o /tmp/name '<url>'`).
When curl fails on a GitHub user-attachment URL, read the `gh-attach` skill.
Re-read the issue after each `gh` write.

The first lines of a log name the build, the game dump, and the device.
When those lines disagree with the form or a comment, quote them and ask for a log from the failing run.

`.github/workflows/issue-reply.yml` already comments on a new issue and names gaps from `docs/reporting.md`.
Ask again only for a gap that comment missed.
A later edit can close a gap the automated comment still names, so check the current body and every comment before an ask.

A GitHub-renamed attachment is the file it names: `nsmbu (1).log` and `nsmbu.1.log` are `nsmbu.log`.
Count that field present.

Write comments to a temp file and post with `gh issue comment <n> --body-file <file>`.
Follow the `pr-comments` skill for the note callout.
Keep the robot emoji on the attribution line.
Player text uses short active sentences and American spelling.

Apply the first matching rule.
Leave the issue unchanged when no rule matches.

## Translate

IrishBruse only speaks English.
When the title or the reporter's prose is not English, translate both.
Leave each `###` form heading, log, code fence, URL, version, `[RL-...]` token, and file name as written.
Skip when the title and prose are already English, or a comment already says an AI translated them.

Post this notice as its own comment.
Later rules post their own comments.

```md
> [!NOTE]
> 🤖 **<model> responding on behalf of the user**

An AI translated this issue's title and description into English. IrishBruse only speaks English. The original text is still in the edit history.

<The same sentences in the language the report was written in.>
```

Then `gh issue edit <n> --title <title> --body-file <file>`.
Later rules use the English title and description.

When a follow-up comment is not English or is too short to act on, translate it first and say how you read it in the reply.

## Duplicate

Two open issues are the same defect when they report the same failure in the same place.
Keep the issue with the most detail in the body, comments, and attachments.
Translate a cluster issue first when its title or description is not English.
Close each other issue with `gh issue close <n> --duplicate-of <canonical>`.
When the match is unclear, leave both open.
When the issue under work closes as a duplicate, stop on that issue.

## Published fix

The issue number is in a published `## [X.Y.Z]` block.
A published release is `gh release view vX.Y.Z` with `isDraft` false.
`## [Unreleased]` and a heading with no such release are not this rule.

When `stateReason` is `REOPENED` and the newest comment reports a failure, leave the issue open.
Ask for what that comment still lacks, and remove `fixed in dev` when it names the earlier fix.

Otherwise post the published-fix comment unless a comment already asks the reporter to try that same version.
Close with `gh issue close <n> --reason completed`.
Remove `fixed in dev` when it is present.

```md
This is fixed in <X.Y.Z>.
Please try that release.
Reopen this issue if it still happens, and attach a new log from that run.
```

## Unreleased fix

The issue number is under `## [Unreleased]`, or under a `## [X.Y.Z]` heading that is not a published release, or the user confirms the fix is on main.
Add `fixed in dev` when it is missing.
Post the comment in the fixed-in-dev reference unless a comment already says the fix is on main and not in a release yet.
Leave the issue open.

## Gaps

Merge later comments into the body you check.
A renamed log from the rule above counts as the named file.
Write `{"issue": {"title": ..., "body": ..., "labels": ...}}` from that view, then run:

```bash
python3 .github/scripts/issue_reply.py <event.json> CHANGELOG.md
```

When `"needs_more_info": true`, post the gaps comment unless a comment already asks for those same gaps, and add `needs more info`.
Name each gap the checker listed, and the log path from `docs/reporting.md`.
Ask for those files.
Leave save states out.

When an attached log does not show the cause, ask for the matching Logs box.
Match the report to one row in the Extra logs table in `docs/reporting.md`.
The box is on when the log contains `[log] <Box> on` for Performance, Graphics, Input, Audio, or Stalls.
Ask them to open Settings, then the Debug tab, then Logs, turn that box on, play until the problem happens, turn the box off, and attach the new `nsmbu.log`.
On Android, name **Share log**.
A comment that already names that box ends this ask.

When `"needs_more_info": false` and `needs more info` is present, remove the label:

```bash
gh issue edit <n> --remove-label "needs more info"
```

## Labels

Add every missing label from `gh label list` that the report needs: `bug`, `enhancement`, `documentation`, `performance`, `Mac/IOS`.

## Close reasons

Close with the reason that fits: `completed` for a shipped fix, `duplicate` with `--duplicate-of`, `not planned` for missing data.
When the user directs a close while gaps are open, the comment carries the full ask and how to reopen.
When a reply adds a new symptom, keep this issue on the first symptom and ask for a new issue for the next one.
