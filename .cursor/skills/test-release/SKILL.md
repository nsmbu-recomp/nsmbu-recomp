---
name: test-release
description: "Publish a named NSMBU pre-release for one issue, such as issue-98. Use when the user asks for a test release, a test build, or a package for a reporter to try. A v* tag or devel-build uses the release skill."
---

# Test release

Publish one named pre-release from `/home/econn/git/nsmbu-recomp`.
The git tag is the name. It is a pre-release and it is never latest.
Re-running the same name replaces only that tag.
A `v*` tag or `devel-build` uses the `release` skill.

## Name

A bare issue number becomes `issue-` plus that number (`60` becomes `issue-60`).
`.github/workflows/release.yml` rejects `devel-build`, `latest`, a name that starts with `v`, and any name that is not `issue-60` shaped.

## Stages

Skip a stage that is already done.

1. **Ref.** The fix is already on `origin`.
   Push the branch when the commit is only local.
   Done when `git rev-parse <branch>` equals `git rev-parse origin/<branch>`.
2. **Dispatch.** Record `gh release view devel-build --json targetCommitish -q .targetCommitish` first.
   From this checkout:

   ```bash
   gh workflow run release.yml --ref <branch> -f test_name=<name> -f dry_run=true -f devel_build=false
   ```

   Dispatch `release.yml` itself.
   The `test release` workflow has no checkout, so the same `gh workflow run` inside it fails with `fatal: not a git repository`.
   `dry_run=true` still publishes this tag.
   The version job sets `publish=false` and `test_tag` to the name.
   The publish job creates the pre-release when `TEST_TAG` is set.
   `devel_build=false` leaves the rolling `devel-build` tag alone.
   The workflow errors when both are set.
3. **Watch.** Find the run with `gh run list --workflow=release.yml --limit 3` and wait with `gh run watch <id> --exit-status`.
   Watch that `release` run.
   A `macos-15` job that stays queued with no steps and is then cancelled is a missing runner.
   Rerun those jobs with `gh run rerun <id> --failed`.
   The run packages every platform.
   Follow the long-running background tasks skill while waiting.
   On failure, report the run URL and the failing step from `gh run view <id> --log-failed`, then stop.
4. **Check.** Done when `gh release view <name> --json isPrerelease,targetCommitish,url` shows `isPrerelease` true and `targetCommitish` equal to the dispatched commit, and `devel-build` still points at the commit recorded in Dispatch.
   Report the release URL, the run URL, and the asset for the reporter's platform.
   The Windows x64 zip is `NSMBU-<latest>-test.<name>.<sha8>-windows-x86_64.zip`.
5. **Comment.** When the user asked to tell the reporter, follow the `pr-comments` skill and comment on the issue.
   Lead with the release URL, name the zip for their platform, and say what to try.
   When the build asks for a log, say the portable Windows log is `data/nsmbu/logs/nsmbu.log`.
   Skip this stage when the user did not ask for a comment.
