# Release workflow watch

Default wait from the repo root:

```bash
gh run list --workflow=release.yml --limit 3
gh run watch <run-id> --exit-status
```

Use a background monitor only when the run will take many minutes and the harness ends the turn before `gh run watch` returns.
On **macOS zero-step cancel** only, stop blocking on overall success and follow the rerun steps below instead.

## Partial publish

`publish` uses `always()` and can finish while a platform job failed or was cancelled.
`release.yml` logs a warning per missing platform and attaches only artifacts that built.
The GitHub Release can be public (`isDraft` false) while the workflow conclusion is `failure`.

Done for shipping: tag on `origin`, release exists, `isDraft` false.
Report the run URL, the release URL, the workflow conclusion, and which platform jobs did not succeed.

## macOS zero-step cancel

When the `macos` job has `conclusion: cancelled` and **zero steps**, GitHub cancelled it before a runner started.
That is a missing `macos-15` runner, not a compile failure.

Wait until every other platform job has finished building.
Then rerun only the failed jobs:

```bash
gh run rerun <run-id> --failed
```

Watch the `macos` job until it succeeds or fails with steps.

## macOS after publish already ran

Rerunning `macos` does **not** re-run `publish`.
To add the Mac zip to an existing release, download the `release-macos-arm64` artifact from the run and:

```bash
gh release upload vX.Y.Z <path-to.zip> --clobber
```

Recompute or extend `SHA256SUMS.txt` on the release if the project ships that file for every asset.