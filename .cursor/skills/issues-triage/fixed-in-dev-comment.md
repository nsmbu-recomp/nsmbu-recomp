# Fixed in dev - GitHub issue comment

Use when a tracked issue is fixed on `main` and that fix is **not** in a published release yet.
Read the `pr-comments` skill for the note callout.
Show the full comment and wait for approval, as `AGENTS.md` requires, then post with `gh issue comment`.

Leave the issue **open**.
Add `fixed in dev` when it is missing: `gh issue edit <n> --add-label "fixed in dev"`.

## Skip

Do not post again when the issue already has a comment (from anyone on the team) that says the fix is on **main** and **not in a release yet**, and asks the reporter to try the **next release** or a `main` build.
If you are unsure, read the comments before you draft.

## Body

Lead with the conclusion in plain language for the reporter (what was going wrong, what we changed).
Pull facts from the `CHANGELOG.md` **Unreleased** line that cites the issue, and from the code change if you need detail.
Do not paste stack traces, guest addresses, or env var names unless the reporter is clearly a developer.

Mention an automated regression by name only when one exists (for example `ctest -R gx2_fence`).
Point log paths at `docs/reporting.md` and the issue form (crash log, `nsmbu.log`, setup log).

## Template

Customize every section, delete lines that do not apply.

```md
> [!NOTE]
> **<model> responding on behalf of the user**

This should be fixed on **main** (not in a release yet).

<One or two sentences: what happened and what we changed, in player language.>

Please try the **next release** after this ships, or a build from current `main` if you compile from source. If it still happens, comment here or reopen with the **full** log from your logs folder (including the `CRASH:` block when there is a crash log, not only a short paste from the launcher), plus your game version and hardware.

<Optional: Thanks for the report / thanks for the screenshots.>
```

## After posting

Refresh `issues/<n>/` the way the issues-triage skill does, then confirm the comment URL, the `fixed in dev` label, and that the issue is still open in `issue.md`.

## Published release

When the fix ships in `vX.Y.Z`, follow the **Issues** heading in the `release` skill.
Use a different comment that names the release, close as completed, and remove `fixed in dev`.
Do not post the fixed-on-main comment.