---
name: release
description: "Ship or prepare an NSMBU release, or run the packaged installer through shader precompile to a visible game window. Use for v* tags, test or prerelease builds, and full graphical setup checks. Read the checkout and finish the stage that is not done yet."
---

# Release

Ship a GitHub Release from `/home/econn/git/nsmbu-recomp`.
When the request is a test build, a development build, or a prerelease, follow [Prerelease](references/prerelease.md) and stop.
For a normal versioned release (`vX.Y.Z`), launch the **`release`** subagent with Task (`subagent_type` `release`).
Pass the version and `post_issues` only when the user approved issue comments or asked to reply and close issues.
Otherwise follow this skill in the parent only for prepare or review, or when the subagent is unavailable.
Read the request and the checkout, then do the first heading whose done condition is still false.
When you read a GitHub issue, read `issues/<n>/` the way the `issues-triage` skill does.
Stop before Push when the user asked to prepare or review and the version block is still uncommitted.
Continue through Tag when the user asked to publish or tag.

## Version

Confirm `X.Y.Z` when the user did not name one (example `0.4.0`).
The changelog heading is `## [X.Y.Z] - YYYY-MM-DD` with today's date.
The git tag is `v` plus that string (`v0.4.0`).
`tools/release/notes.py` copies that block into the GitHub Release body, so the heading has to be in the tagged commit.
A changelog edit after the tag is published needs `gh release edit` to change the body.

## Worktree

Do Branch, Changelog, Fixed in dev, Checks, Push, and Tag in a git worktree at `/home/econn/git/nsmbu-recomp-release`.
Leave the checkout that invoked this skill as it is.
Run git commands with `git -C /home/econn/git/nsmbu-recomp-release`.

Reuse that path when it is already a worktree of this repo.
Stop when the path exists and is not a worktree of this repo.

`git fetch origin` in the invoking checkout, then add the worktree on the ref from Branch:

```bash
git worktree add /home/econn/git/nsmbu-recomp-release <branch>
```

When `<branch>` is already checked out in another worktree, add it detached at `origin/<branch>` instead.
Fast-forward the worktree to its upstream (`git pull --ff-only` on a branch, or `git checkout --detach origin/<branch>` when detached).
When that ref has diverged from its upstream, stop and report that.

`git submodule update --init vendor/decomp vendor/fmt vendor/imgui vendor/xxHash vendor/metal-cpp` in the worktree before a build.
When `git submodule update` refuses to check out `vendor/decomp` because untracked paths under `include/` or `lib/ffl/` would be overwritten, the worktree likely has an old nested checkout at a different commit than the gitlink.
In the release worktree only: `rm -rf vendor/decomp`, then run the submodule `update` line again.
Run that removal only in the release worktree unless the user asks to clean the invoking checkout too.
Done when `git -C /home/econn/git/nsmbu-recomp-release submodule status vendor/decomp` matches the gitlink on `HEAD`.
`game/` dumps are gitignored and stay in the invoking checkout.
Link each ignored entry under that checkout's `game/` into the worktree `game/` (`active`, version folders, keys, and disc images).
`game/README.md` stays the tracked file.

## Branch

Use the open pull request whose head is `X.Y.Z`, or the branch the user names.
With no such branch, use `main`.
Leave other open pull requests as they are.
Done when the worktree is on that ref and matches its upstream.

## Changelog

Done when `CHANGELOG.md` has `## [X.Y.Z]` and `## [Unreleased]` is empty.
When it is not, follow the `changelog` skill in the worktree.

## Fixed in dev

Each issue number in `## [X.Y.Z]` gets `fixed in dev` when that label is missing.
Leave the issue open.
`gh issue edit <n> --add-label "fixed in dev"`
When the issue already has the label, leave it.
When an issue gets the label here and has no fixed-in-dev comment yet, read the **fixed-in-dev** comment reference in the `issues-triage` skill, show the full comment, wait for approval, then post.
After `vX.Y.Z` is pushed to `origin`, skip the fixed-on-main comment.
Wait for `gh release view vX.Y.Z` with `isDraft` false, then use the **Issues** heading.
Done when each cited `issues/<n>/issue.md` shows the label and any needed fixed-in-dev comment, the block names no issues, or the GitHub Release `vX.Y.Z` already exists and is not a draft.
The Issues heading takes the label off after that release exists.

## Checks

Run this installer test in the release worktree.
The default path is **Window** and **Game** with `--automate`.
Use **Manual check** when the user asks for a full installer or visible launch outside a versioned release, or when you are not driving `--automate`.
Done when the test below is done, or when `HEAD` there already contains `## [X.Y.Z]` and `git status` is clean.
A failure from any other checkout, or from a binary that does not match `game/`, is a checkout mistake.
Use the release worktree and rerun.
Keep every fix in the worktree with the changelog edits.
When stopping here for review, report the version, branch, the installer result, and `git diff --stat`.
List anything still broken.
Linux does not compile the macOS or Windows package jobs.
Those failures show up in `gh run view <id> --log-failed`.

### Package

`python3 tools/release/host_artifacts.py --no-open` deletes `build/installer` before it writes the new package.
When `build/installer/data/install.json` exists, move `build/installer/data` aside first and put that same directory back at `build/installer/data` after the package is written.
Done when `build/installer/nsmbu-launcher` exists and that `data` directory is back in place.

### Which run

Read `version` in `build/installer/data/install.json` and in `build/installer/sdk/manifest.json`.

- The same version: Recompile shaders. The game code already built for this version stays.
- A different version, with `install.json` present: Update to this release. The compiler download and the chosen game folder stay. Translation and the compile still run.
- No `install.json`: Welcome, then the extracted folder.

The extracted folder is `game/` plus the single name in `game/active`, when that path is a directory.
`game/active` is a text file.

A save is present when `build/installer/data/nsmbu/save/user/rp_personal_savedata.dat` exists.
The setup Save screen appears only when that file is absent.

### Window

Start `build/installer/nsmbu-launcher --setup --automate SCRIPT --screenshots DIR` on the display in front of the machine.
`SCRIPT` is a JSON array in a temp file. `DIR` is a temp directory.
Each object has `screen`. It can also have `click`, `set`, `idle`, `when_step`, and `shot`.
`idle` waits until the current request finishes.
`when_step` waits until that install step shows a count above zero.
Leave the video driver on the display. Stop when there is no display, report that, and leave the window unopened.

Same version:

```json
[
  {"screen": "menu", "click": "Recompile shaders"},
  {"screen": "shaders", "idle": true, "shot": "shaders.png", "click": "Play"}
]
```

Update, when a save is present:

```json
[
  {"screen": "menu", "click": "Update to this release"},
  {"screen": "installing", "when_step": "shaders", "shot": "shaders.png"},
  {"screen": "done", "click": "Play"}
]
```

Update or the first install, when no save is present, put this object before the done step:

```json
{"screen": "save", "click": "Continue"}
```

The first install starts with these two objects, then the installing, save, and done objects:

```json
[
  {"screen": "welcome", "click": "Continue"},
  {"screen": "source", "set": {"source": "<extracted folder>"}, "idle": true, "click": "Next"}
]
```

Done when the setup window shows the shader count and `build/installer/data/setup.log` contains `Shader precompile finished`.

### Game

The last `click` is Play.
The setup window closes and the packaged executable under `build/installer` opens on the same display.
That window shows the title, the file select, or the new-save message.
The user closes that window once the picture is on screen.
On Cinnamon Wayland, an X11 region grab of the TV window can be black while `setup.log` and `[display]` in `nsmbu.log` show the game running.
Treat `Shader precompile finished` in `setup.log` plus game log lines through FileSelect or title as done when the TV window is a native Wayland client.
For a picture, use the compositor window capture (`org.cinnamon.Screenshot.ScreenshotWindow` on Cinnamon) or let the user confirm the window.
Done when the window is gone.

### Manual check

The check is the packaged setup window on the display, through shader precompile, then the game window on that same display.
A package build that never opens the window, a terminal setup, or a hidden boot does not finish this path.
The setup process and the game stay up until you quit them.
Start each one in the background or under `timeout`.

Complete **Package** first, then follow **Which run** and the save rules above.

Start `build/installer/nsmbu-launcher --setup` on the display in front of the machine.
The setup window stays on that display through shader precompile.
On a new package, continue from Welcome and choose the extracted folder: `game/` plus the name in `game/active`.
When the menu says this release is already prepared, choose Update or Repair so shader precompile runs again.
Done when the setup window shows the shader count and `build/installer/data/setup.log` contains `Shader precompile finished`.
Stop when there is no display. Report that, and leave the hidden path unused.

On the done screen or the menu, choose Play.
The game window stays on the same display.
The process is the packaged executable under `build/installer`.
Done when that window shows the title, the file select, or the new-save message, using the same Wayland and log fallback rules as **Game** above.
Quit the game and the setup window after that picture is on screen.

## Push

Move the worktree onto `main` and fast-forward when this heading starts on another ref.
When `main` is already checked out elsewhere, detach the worktree at `origin/main` instead.
When `## [X.Y.Z]` is absent from `CHANGELOG.md` on that `main`, stop and report that the version block is still on the other branch.
When `CHANGELOG.md` has local changes and every other path is clean, commit that file and push `main` (`git push origin HEAD:main` from a detached worktree).
The commit message is `Release X.Y.Z`.
The push runs `.githooks/pre_push.py`: the release workflow guards, a zig Release compile of this tree, then `ctest`, `installer/test_setup.py`, and `recomp/test_builds.py`.
When that hook fails, fix the failure and make a new commit.
When any other path is modified, stop and report those paths.
Done when the worktree `HEAD` equals `origin/main` and that commit contains `## [X.Y.Z]`.

## Tag

`git tag vX.Y.Z`, then `git push origin vX.Y.Z`.
`.github/workflows/release.yml` publishes on that tag push.
The tag pattern has to be `v*`.
When the tag already exists on `origin` and `main` has moved, replace it: `git tag -d vX.Y.Z`, `git push origin :refs/tags/vX.Y.Z`, `git tag vX.Y.Z`, `git push origin vX.Y.Z`.
When the user asks only to watch or report, report the run and leave the tag.
Dry run without publishing: `gh workflow run release.yml -f dry_run=true`.
Use that only when the user asks for a dry run.

## Watch

Find the run with `gh run list --workflow=release.yml --limit 3` and wait with `gh run watch <id> --exit-status` when every platform job must be green.

Partial publish: `publish` can finish while a platform job failed or was cancelled.
`release.yml` omits that platform and still creates the release.
Read [Watch details](references/watch.md) for the macOS zero-step cancel and when the release is done anyway.

On success, report the run URL and `gh release view vX.Y.Z --json url -q .url`.
Confirm `gh release view vX.Y.Z --json isDraft -q .isDraft` is `false`.
On failure, report the run URL and the failing step from `gh run view <id> --log-failed`, then stop.
After a person lands a fix on `origin/main`, return to Tag.
Done when the tag is on `origin`, `gh release view vX.Y.Z` reports `isDraft` false, and you have reported the run URL and release URL.
When the run conclusion is not `success`, report which platform jobs failed or were cancelled and which assets the release lists.

## Issues

After the GitHub Release `vX.Y.Z` exists and is not a draft, comment on each open issue whose number is in `## [X.Y.Z]`.
Say the fix is in `X.Y.Z`.
Tell them to reopen the issue if it still happens.
Show the full comment and wait for approval, as `AGENTS.md` requires, then post with `gh issue comment`.
When the user tells you to reply, close, or update the cited issues after the release is public, that instruction is approval to post the **Issues** comment and close without showing the draft again.
Follow the `pr-comments` skill for the note callout.
Close the issue: `gh issue close <n> --reason completed`.
When the issue has `fixed in dev`, remove it: `gh issue edit <n> --remove-label "fixed in dev"`.
Skip an issue that is already closed.
Done when each `issues/<n>/issue.md` shows the issue closed, `fixed in dev` off, and GitHub has returned its comment URL.
