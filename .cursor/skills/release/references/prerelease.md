# Prerelease

A test build, a develop build, or a prerelease uses this reference.
A versioned `v*` tag stays in the release skill.
Publish from `/home/econn/git/nsmbu-recomp`.
Dispatch `.github/workflows/release.yml` from this checkout.
Skip a stage that is already done.

## Which build

A test build is a named pre-release.
A bare issue number becomes `issue-` plus that number (`60` becomes `issue-60`).
The git tag is that name.
The release is a pre-release and stays off latest.
Re-running the same name replaces only that tag.
`devel-build` stays where it is.
`platforms` limits which families build (`macos`, `linux`, `windows`, `android`).
Empty or `all` builds every family.
A list such as `android` or `linux,android` skips the rest.
`platforms` applies only with a named test release.

A develop build is the rolling pre-release `devel-build`.
Dispatch it on `main`.
Re-running replaces that tag.
The release is a pre-release and stays off latest.

Set one of those two.
The workflow errors when both are set.
`devel-build`, `latest`, and a name that starts with `v` are reserved as test names.
A test name looks like `issue-60`: it starts with a letter or digit, then has up to 40 letters, digits, dots, underscores, or hyphens.
A name that starts or ends with a dot, or that contains `..`, is rejected.

## Stages

### 1. Ref

The commit is already on `origin`.
Push the branch when the commit is only local.
A develop build uses `main`.
Done when `git rev-parse <branch>` equals `git rev-parse origin/<branch>`.

### 2. Dispatch

Record `gh release view devel-build --json targetCommitish -q .targetCommitish` first.

Test build, from this checkout:

```bash
gh workflow run release.yml --ref <branch> -f test_name=<name> -f dry_run=true -f devel_build=false
```

Android only:

```bash
gh workflow run release.yml --ref <branch> -f test_name=<name> -f dry_run=true -f devel_build=false -f platforms=android
```

Develop build, from this checkout:

```bash
gh workflow run release.yml --ref main -f devel_build=true -f dry_run=true
```

`dry_run=true` still publishes the pre-release.
The version job sets `publish=false`.
A test build sets `test_tag` to the name.
A develop build sets `devel=true`.
The publish job creates the pre-release from that flag.
The version string is `<latest>-test.<name>.<sha8>` or `<latest>-devel.<sha8>`.

Done when `gh run list --workflow=release.yml --limit 3` shows a run for that ref.

### 3. Watch

Wait with `gh run watch <id> --exit-status`.
Watch the `release` run.
Follow the long-running background tasks skill while waiting.
The run packages every selected platform.
A `macos-15` job that stays queued with no steps is still in the queue.
Leave it while the other platform jobs are still building.
When GitHub cancels that job before any step starts, rerun it with `gh run rerun <id> --failed`.
On failure, report the run URL and the failing step from `gh run view <id> --log-failed`, then stop.

### 4. Check

Done when `gh release view <name> --json isPrerelease,targetCommitish,url` shows `isPrerelease` true and `targetCommitish` equal to the dispatched commit.
For a test build, `devel-build` still points at the commit recorded in Dispatch.
`<name>` is the test tag, or `devel-build` for a develop build.
Report the release URL, the run URL, and the asset for the reporter's platform.
The Windows x64 zip is `NSMBU-<latest>-test.<name>.<sha8>-windows-x86_64.zip` or `NSMBU-<latest>-devel.<sha8>-windows-x86_64.zip`.

### 5. Comment

When the user asked to tell the reporter, follow the `pr-comments` skill and comment on the issue.
Lead with the release URL, name the zip for their platform, and say what to try.
When the build asks for a log, say the portable Windows log is `data/nsmbu/logs/nsmbu.log`.
Skip this stage when the user did not ask for a comment.
