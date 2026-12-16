---
name: changelog
description: "Write or edit a player-facing CHANGELOG.md note, or turn Unreleased into the next version block. Use when a change is player-facing, when a fix cites an issue, or when cutting a release. Decomp declarations and bodies go in vendor/decomp/CHANGELOG.md only."
---

# Changelog

`CHANGELOG.md` is what players read.
`tools/release/notes.py` copies one version block into the GitHub Release under `## Changelog`.
That copy is the notes only.
Install steps, checksums, and scan results stay out of this file.

## Which notes

A note belongs here when a player can see it or act on it: setup, a crash, the picture, the sound, controls, or the Mods tab.
A note that only names a source file, a guest address, a test flag, or a CI job does not.
When the change is speed or a picture, say what the player waits for or sees.

Decomp work stays out of this file.
Record each declared or decompiled piece in `vendor/decomp/CHANGELOG.md` under `## YYYY-MM-DD` instead (date-only, no versions).
Also update `vendor/decomp/docs/progress.md` per `vendor/decomp/AGENTS.md`.
The decompile agent owns those decomp tracking files.

Every version block uses this form, including releases that already shipped.
A release cut writes the new block and leaves the older blocks as they are.

## Form

The notes match the "What's new" section of Wind Waker HD v0.6.2.
That is the summary and the bullets.
Nothing above that section.

A block has this shape:

1. One opening paragraph. Name what a player would notice. Put the issue numbers for those headline fixes at the end of the paragraph.
2. Then only the headings that have notes, in this order: `### New`, `### Changed`, `### Fixed`, `### Removed`.
3. Each bullet is one change. Start with a short **bold name**, then a period, then the sentences.

The bold name says what changed, in the player's words.
The sentences say where it shows, what used to happen, and what happens now.
Name the screen, the button, and the message the player sees.
When a fix has an issue, put `(#n)` after the bold name.

Fold the steps of one change into that one bullet.
A command the README lists, such as `--open`, is one bullet.

Keep the headings `## [Unreleased]` and `## [X.Y.Z] - YYYY-MM-DD`.
Issue replies and `tools/release/notes.py` read those headings.
Unreleased has no date.
At a release cut, point the compare links at the bottom at the new tag.

On an ordinary commit, refresh the opening paragraph when the main changes are no longer what it names.
The paragraph starts with the change. It does not name the previous version.

## Add a note

1. Read `## [Unreleased]`.
2. Put the note under New, Changed, Fixed, or Removed.
3. Write the bold name and the sentences in Form.
4. Refresh the opening paragraph when it no longer names the main changes.
5. Done when a player can tell what they will see, and a tracked fix cites `(#n)`.

## Cut a release

1. Read `## [Unreleased]`.
2. Drop a note a player cannot see. Fold repeated notes for one change into one bullet.
3. Rewrite the opening paragraph so it names what a player would notice. Start with the change.
4. Move the block under `## [X.Y.Z] - YYYY-MM-DD`. Leave `## [Unreleased]` empty.
5. Point the Unreleased compare link at `vX.Y.Z...HEAD`, and add the link for `X.Y.Z`.
6. Done when the new block has the opening paragraph and only New, Changed, Fixed, and Removed. Leave the older version blocks as they are.
