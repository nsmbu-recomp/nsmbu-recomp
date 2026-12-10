# How to write an issue

Use the form that matches the problem.

- During play (graphics, gameplay, sound, controls, or a crash): **In-game bug**
- Setup fails, or the game does not start: **Setup, start or other bug**
- An idea for the port: **Feature request**

On a new issue, a GitHub Action posts one comment.
The comment links this page.
When a gap below is open, the comment names it and adds the **needs more info** label.

## What to include

1. Install the [latest release](https://github.com/nsmbu-recomp/nsmbu-recomp/releases/latest) and try the same steps again.
2. Write what you see, and what you expected.
3. Write the steps, and include the exact error text.
4. For a level, name the world and the course.
5. Name the release (for example v0.13.1), the game dump, the platform, the CPU, the GPU, and the RAM.
6. Drag one log file into the form. The tables below name the file and the folder.
7. Leave save states out of the issue. `slotN.bin` contains the game code and data.

A screenshot can show the problem. Drag the log file into the form as well.

## Common gaps

The Action checks this list on each new issue.

| What the report shows | What to add |
| --- | --- |
| The Logs field is empty, or the issue has only a screenshot | Drag the log file into the form |
| The Logs field has a short note and no file | The log file itself |
| A zip, and the file name is not a log | `nsmbu.log`, `crash-<date>-<time>.log`, or `setup.log` from inside the zip |
| The report describes a crash, and there is no `crash-<date>-<time>.log` | The newest crash log in the logs folder |
| Setup failed, and there is no `setup.log` | `setup.log`, or use **Copy log** in the setup window |
| Only setup job files (`setup-compile.log`, `setup-translation.log`, `setup-host.json`, `setup-state.json`) | `setup.log`. After a crash, also the crash log or `nsmbu.log` |
| A problem during play, and there is no `nsmbu.log` | `nsmbu.log` |
| Android, and there is no file from **Share log** | **Share log** in the setup app. That share includes `nsmbu.log` and the setup job logs. Copy `crash-<date>-<time>.log` from the logs folder |
| Game version is **Not sure** | The dump name when you know it: USA 1.3.0, Europe 1.3.0, a base disc, or NSMBU + NSLU |
| A required field is empty or **Not sure** | That field: what happens, the steps, the place, the version, the platform, or the hardware |
| The version is not a release number and not a commit id | The release, such as v0.13.1, or the commit from `git rev-parse --short HEAD` |
| The version is more than two releases behind the latest | A new try on the latest release, and a new log from that run |
| A save state (`slotN.bin`, `slot1.bin`, and the other slot files) | Remove it. Write the world and the course instead |

The three newest releases in [CHANGELOG.md](../CHANGELOG.md) are current.
Older releases are more than two behind.
A commit id is current.

## Which log to attach

Attach the newest useful log.
Prefer the crash log after a crash, the run log for a problem during play, and the setup log when install or start fails.
Keys never appear in these logs.

| Situation | File | Notes |
| --- | --- | --- |
| Game crash | `crash-YYYYMMDD-HHMMSS.log` | Pick the newest stamp in the logs folder |
| Problem during play, when the game stays open | `nsmbu.log` | Current run. The previous run is `nsmbu-previous.log`. The file records the pace about every 5 seconds, and at most one slow-frame line each second |
| Installer or first start failed | `setup.log` | Use **Copy log** in the setup window when you can |
| Setup window itself failed | `setup-window.log` | Or the fallback path below when `data/` is not writable |

## Extra logs

The next release adds these boxes. v0.13.1 does not have them.

After you install that release, open Settings, then the Debug tab, then **Logs**.
Each box is off until you turn it on.
The box adds many lines to `nsmbu.log`.
The game runs slower, and the file grows quickly.
Turn the box on, play until the problem happens, turn the box off, and attach that `nsmbu.log`.

| Problem | Box |
| --- | --- |
| Low frame rate, stutter, or a hitch | Performance |
| Wrong picture, flicker, or a missing graphic | Graphics |
| Controller, gyro, or rumble | Input |
| Sound | Audio |
| A freeze or a long pause | Stalls |

A crash log is still the file to attach after a crash.
Use a Logs box when the crash log, or a normal `nsmbu.log`, does not show the cause.

## Where the log files are

Run and crash logs live under `…/logs/` next to settings.

| How you run the game | Logs folder |
| --- | --- |
| Portable release (zip with `portable.txt`. The usual macOS, Windows, or Linux zip) | `<release>/data/nsmbu/logs/` |
| Linux AppImage (no `portable.txt`) | `~/.config/nsmbu/logs/` |
| Non-portable install on Windows | `%APPDATA%\NSMBU\logs\` |
| Non-portable install on macOS | `~/Library/Application Support/NSMBU/logs/` |
| Built from source (`nsmbu launch` or `nsmbu run`) | `<repo>/nsmbu/logs/` |
| Android | `Android/data/org.nsmbrecomp.nsmbu/files/config/nsmbu/logs/` |

On each start the previous `nsmbu.log` is renamed to `nsmbu-previous.log`.
Then a new `nsmbu.log` is opened.
Crash handlers write `crash-<date>-<time>.log` into the same folder.
Set `NSMBU_LOG_FILE` to write somewhere else, or to `0` to skip the file.

On Android, **Share log** in the setup app shares `nsmbu.log` and `nsmbu-previous.log`.
It also shares the current setup job status and the latest extract, translation, compile, and link logs.
Key files and the imported dump are not included.
Copy a crash log from the logs folder above. **Share log** leaves that file out.

## Setup logs

The installer writes `setup.log` in the data folder.

| How you install | Setup log |
| --- | --- |
| Portable release | `<release>/data/setup.log` |
| Linux AppImage | `~/.local/share/nsmbu/setup.log` (or `$XDG_DATA_HOME/nsmbu/setup.log`) |
| Non-portable Windows | `%LOCALAPPDATA%\NSMBU\setup.log` |
| Non-portable macOS | `~/Library/Application Support/nsmbu/setup.log` |

When the setup window cannot continue, it also appends to `setup-window.log` in that same data folder.
When the data folder is not writable, the window uses a fallback file.

| System | Fallback |
| --- | --- |
| macOS | `~/Library/Logs/NSMBU setup.log` |
| Windows | `%TEMP%\NSMBU setup.log` |
| Linux | `$TMPDIR/nsmbu-setup-log.log` (or `/tmp/nsmbu-setup-log.log`) |

`--data-dir` or `NSMBU_DATA_DIR` moves the data folder.
`setup.log` follows it.

## Save states

Do not attach `slotN.bin`.
That file contains game code and data.
A portable state is a different file. See [portable save states](features/portable-save-states.md).

## Read a crash address

This section is for someone who works in this repository.

In a source checkout the current run log is `nsmbu/logs/nsmbu.log`.
The previous run is `nsmbu/logs/nsmbu-previous.log`.
Crash dumps in that folder are `crash-YYYYMMDD-HHMMSS.log`.
Guest `lr`, `ctr`, call-chain, and aux values in a crash log are addresses of the **running** build.
USA 1.3.0 is the identity. Those code addresses are already the canonical ids in [builds.md](developer/builds.md).

1. Save the log.
2. Read the `[boot] game version` line.
   The name in parentheses is the build (`USA`, `USA_V0`, `EU`, `EU_V0`, `NSMBU_NSLU_USA`, `NSMBU_NSLU_EU`), next to the title id and title version.
3. Load that build from `recomp/builds.py` with `by_name`, or with `by_title_version` when you have the title id and title version.
4. `Build.canon_code(addr)` is the USA code id.
   A data address uses `build._data.unapply(addr)`.
5. The nearest lower line in `recomp/headers_names.txt` names the symbol ([names.md](developer/names.md)).
6. Match `CHANGELOG.md` Unreleased and `nsmbu test --list` summaries that cite the issue before you start a new repro.

`NSMBU_USER_DIR` (set by the `nsmbu` CLI to `<repo>/nsmbu`) moves settings and the logs folder with it.
`portable.txt` next to the game binary wins over `NSMBU_USER_DIR` and keeps logs under that release's `nsmbu/logs`.
Profile and replay tools may set `NSMBU_LOG_FILE` (see [performance.md](developer/performance.md) and [automation.md](developer/automation.md)).
Those paths are for local measurement, not for player bug reports.
