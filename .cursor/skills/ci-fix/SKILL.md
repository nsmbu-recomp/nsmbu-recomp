---
name: ci-fix
description: Check CI on the current branch after a push, fix failing checks, and push again until green. Use when the user says fix CI, ci-fix, green the branch, or /ci-fix.
---

# CI fix

Invoking this skill authorizes commits and pushes on the current branch when they fix CI.
It does not open or update a pull request, mark a PR ready, or merge unless the user asks separately.
Stay on the current branch.

The run is done only when every CI check on the branch's current remote head has finished and passed.
Until then, the run is not done.

## Track

Copy this list at the start and check items as you go.

- [ ] Head
- [ ] CI snapshot
- [ ] Diagnose and fix
- [ ] Push
- [ ] Green

Check an item when that step's Done line is true.
On a blocker, leave the current item unchecked.

## 1. Head

Detect **trunk** the way the `pr` skill does.

```bash
git status -sb
git branch -vv
git rev-parse HEAD
gh pr view --json number,url,headRefOid,state 2>/dev/null || true
```

Done when you know the branch name, local `HEAD`, and whether an open pull request exists.
The commit CI must judge is the remote head after any push in this run, or `HEAD` when the branch is not on the remote yet.

## 2. CI snapshot

Read which workflows this repo runs under `.github/workflows/`.
Match failing jobs to local commands before you edit code.

When an open PR exists on this branch, use it as the CI anchor.

```bash
gh pr checks <number> --required
gh pr view <number> --json headRefOid -q .headRefOid
```

When there is no PR, use the latest workflow runs for the branch.

```bash
gh run list --branch "$(git branch --show-current)" --limit 10
gh run view <run-id> --json conclusion,status,event,headSha,workflowName
```

When GraphQL is rate limited, follow the `babysit` skill and use the REST check-runs API.

Pending checks are not failures.
Wait until every check has a final conclusion or you hit a blocker below.

When a PR exists, follow the `babysit` skill: start `pr-wait <number> --until green --timeout 45m` in the background and use AwaitShell until it exits or reports failure.
An exit 4 is a timeout; restart the wait after you push a fix.
An exit 0 with every check green completes step 5 and the whole skill.

When there is no PR, poll with `gh run view` until the latest run for `headSha` is completed, or use `gh run watch <run-id>` when you already have the run id.

Treat SonarCloud like the `babysit` skill: advisory only.
A red Sonar check does not block this skill.

Done when you have a list of every non-advisory check on the current remote head and each one is green, or you have at least one failed check to fix.

When every check is green, skip to **Reply**.

## 3. Diagnose and fix

Work one failing check at a time, newest first on the current head.

Pull logs before you change code.

```bash
gh run view <run-id> --log-failed
```

When logs are huge or unclear, launch the **ci-investigator** subagent once per check.
Give it the PR number or run URL, the check name, and the failing step.
Use its summary; verify against the log and source before editing.

Classify the failure.

- **Branch defect**: reproduce locally, fix in this branch, continue.
- **Flake**: retry the workflow or job once with `gh run rerun <run-id> --failed`.
  When the retry is green, continue at step 2.
  When it fails again with the same step, treat it as a branch defect if the log still points at this diff, otherwise stop with a blocker.
- **Infrastructure or upstream**: stop and report.
  Tell the user it is registry, quota, or runner failure and wait for upstream recovery instead of changing application code.

Reproduce locally when the workflow has an equivalent command.
Follow the **Pre-check** section of the `ship` skill for commands the PR workflows already run.
Run only the job or step that failed when that is enough to verify the fix.

Fix with the smallest correct diff.
Keep edits scoped to the failing check and its direct cause.

Done when every failing check from step 2 has a local fix or a documented flake retry, and every local repro command you ran exits 0.

## 4. Push

Commit every change that belongs to the CI fix.
Leave unrelated dirty paths unstaged.

```bash
git push -u origin HEAD
```

Use `git push --force-with-lease` only after a rebase the user asked for or that this skill needed to sync with trunk.

Done when the remote branch points at the commit that contains the fix.

## 5. Green

Return to step 2 on the new remote head.
Repeat steps 2 through 4 until every non-advisory check is green or you are blocked.

When a PR is open, prefer `pr-wait` from step 2 over manual polling once fixes are pushed.

Done when `gh pr checks` shows every required check passed on `headRefOid`, or when every completed workflow run for the branch head passed and there is no open PR.

## Blockers

Stop and report when:

- CI fails on trunk and not because of this branch's commits.
- The fix needs secrets, billing, or admin action you cannot take.
- The same check fails three times on three different pushes with the same root cause and your fix did not change the outcome.
- The user asked not to push.

## Reply

When green, a short bullet list: branch, PR URL if any, checks that had failed, what you changed, and confirmation that CI is green on the current head.

When blocked, name the failing check, the error line or conclusion, what you tried, and what you need from the user.