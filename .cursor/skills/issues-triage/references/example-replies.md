# Example replies

Use the scenario that matches the thread.
Every body below is the reply after the `pr-comments` note callout.
The full comment is that callout, one blank line, and the body.

```md
> [!NOTE]
> 🤖 **<model> responding on behalf of the user**
```

Replace `<model>` with the verified model name.
Show the full comment and wait for approval, as `AGENTS.md` requires, before every post.
A step 6 comment uses the fixed-in-dev template instead.
A published-release close follows the release skill.
Player text follows simplified technical English: short active sentences, American spelling.
Each body names what arrived, then gives the one next action.
Fill each `<...>` slot and delete the lines that do not apply.

## The log arrived under another name

Use when the reporter attached a run log that GitHub renamed, such as `nsmbu (1).log` or `nsmbu.1.log`, and the thread still asks for `nsmbu.log`.
Use it also when the reporter says the file they sent is all they have.
Step 4 counts the renamed copy as the named file.
Ask only for what the log still lacks.

```md
Thanks for the log. I have it.
GitHub saved it as `nsmbu (1).log`, and that is the run log I need.

<One ask for what the log still lacks, or: I read the log now and will report what I find.>
```

## The reporter sends screenshots

Use when pictures arrive in place of logs, or the thread asks for logs more than once without a new file.
This replaces a reply that only says to send logs.

```md
Thanks for the screenshots. They show the glitch well.

The log shows what the game did at that moment. It names the cause, and the pictures cannot show it.

Please tap **Share log** in the setup app. Attach the files here.
The share includes `nsmbu.log` and the setup logs.
The log paths are on the How to write an issue page (`docs/reporting.md`).

Keep your data and saves in place. The share works with them in place.
```

On a desktop install, ask for `nsmbu.log` from the logs folder instead of **Share log**.

## The reporter's reply is unclear

Use when a follow-up comment is in another language, or its English is too short to act on.
Translate the comment first, as in step 2.
Write down what it asks before you answer.
Say how you read it, so the reporter can correct you.

```md
I read your message as: <one sentence with your reading of their words>. Is that right?

If that is right, <the one next action for that reading>.
```

## The log does not match the report

Use when the log names a different build, dump, or device than the report.
The first lines of the log name the running build and the device.
Quote the line that disagrees, then say what to send instead.

```md
Your log starts with `v0.15.1-devel.f44b4e3e`. That line names the running build, and it is the old one.
The test build writes `issue-137` in the same line.

Please install the test build again. Start the game once. Then tap **Share log**.
The first lines of the new log should name `issue-137`.
```

When the log header names another device or dump, the reply quotes that line.
It asks for a **Share log** from the device that shows the problem.

## A reply adds a new symptom

Use when the reporter names a problem the issue did not describe.
Keep this issue on the first symptom.
One issue per symptom keeps each fix trackable.

```md
Thanks for the new screenshots. I keep this issue on the background glitch after a pipe exit.

Please open a new issue for the Piranha Plant sprites.
Use the in-game bug form. Name the level. Attach one log from that run.
Then I can fix both problems one at a time.
```

## The issue reopened after a release fix

Use when the issue reopened and the newest comment reports a failure on the release that fixed the first one.
Step 5 treats that comment as a new report.
Ask for a fresh log of the new failure and leave the issue open.

```md
The 0.15.0 fix covered the close after **Play**. Your message shows a different failure: the app opens and closes on the shader screen.

Please tap **Share log** after the loop runs again. Attach the files here.
The issue stays open for this failure.
```

## The log does not show the cause

Use when a log is on file but the box for this problem is off (step 9).
Name the box and give the path to it: Settings, then the **Debug** tab, then **Logs**.

```md
Your log covers the run, but the Graphics lines are missing. The **Graphics** box was off.

Please open Settings, then the **Debug** tab, then **Logs**.
Turn **Graphics** on. Play until the glitch shows. Turn **Graphics** off.
Then tap **Share log**. Attach the new files here.

Keep the run short. These lines slow the game, and the log grows fast.
```

On a desktop install, attach the new `nsmbu.log` from the logs folder instead.
Replace **Graphics** with the box that matches the report: Performance, Input, Audio, or Stalls.

## Closing while the report still needs data

Use when the user directs a close and gaps are open.
The comment carries the full ask, so the reporter can act from it alone.
Name each file and its place in the comment.
Then close with `gh issue close <n> --reason <reason>`: `completed` for a shipped fix, `duplicate` with `--duplicate-of`, `not planned` for missing data.

```md
I close this issue now because the report needs logs to continue.

Please attach `nsmbu.log` from the logs folder.
On Android, tap **Share log** in the setup app.
The paths are on the How to write an issue page (`docs/reporting.md`).

Reopen the issue when the log is here. You can also comment here, and I will reopen it.
```
