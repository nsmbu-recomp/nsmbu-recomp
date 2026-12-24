# Fixed in dev - GitHub issue comment

Use when a tracked issue is fixed on `main` and that fix is not in a published release yet.
Read the `pr-comments` skill for the note callout.

Leave the issue open.
Add `fixed in dev` when it is missing: `gh issue edit <n> --add-label "fixed in dev"`.

## Skip

Skip a second post when a comment already says the fix is on main and not in a release yet, and asks the reporter to try the next release or a `main` build.
Read the comments before you draft.

## Body

Lead with the conclusion in plain language for the reporter.
Pull facts from the `CHANGELOG.md` Unreleased line that cites the issue, and from the code change if you need detail.
Keep stack traces, guest addresses, and env var names for a reporter who is clearly a developer.

Mention an automated regression by name only when one exists (for example `ctest -R gx2_fence`).
Point log paths at `docs/reporting.md` and the issue form.

## Template

Customize every section.
Delete lines that do not apply.

```md
> [!NOTE]
> 🤖 **<model> responding on behalf of the user**

This should be fixed on **main** (not in a release yet).

<One or two sentences: what happened and what we changed, in player language.>

Please try the **next release** after this ships, or a build from current `main` if you compile from source. If it still happens, comment here or reopen with the **full** log from your logs folder (including the `CRASH:` block when there is a crash log, not only a short paste from the launcher), plus your game version and hardware.

<Optional: Thanks for the report / thanks for the screenshots.>
```

## After posting

Run `gh issue view <n> --json state,labels,comments`, then confirm the comment URL, the `fixed in dev` label, and that the issue is still open.

## Published release

When the fix ships in `vX.Y.Z`, follow the **Issues** heading in the `release` skill.
Use a comment that names the release, close as completed, and remove `fixed in dev`.
