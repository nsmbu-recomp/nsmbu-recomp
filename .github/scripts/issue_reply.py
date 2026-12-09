#!/usr/bin/env python3
"""Build the first comment for a new GitHub issue.

The checks match "Common gaps" in docs/reporting.md.
"""

from __future__ import annotations

import json
import re
import sys
from dataclasses import dataclass
from urllib.parse import unquote

DOCS = "https://github.com/nsmbu-recomp/nsmbu-recomp/blob/main/docs/reporting.md"
LATEST = "https://github.com/nsmbu-recomp/nsmbu-recomp/releases/latest"
MARKER = "<!-- nsmbu-issue-reply -->"

BLANK = {
    "",
    "_no response_",
    "n/a",
    "na",
    "none",
    "no",
    "idk",
    "unknown",
    ".",
    "-",
    "?",
    "not sure",
}

REQUIRED = {
    "in-game": [
        "What happens",
        "Steps to reproduce",
        "Where you were",
        "Version",
        "Game version",
        "Platform",
        "Hardware",
    ],
    "setup": [
        "What happens",
        "Steps to reproduce",
        "Version",
        "Game version",
        "Platform",
        "Hardware",
    ],
    "feature": ["What would you like?"],
}

FILE_LINK = re.compile(
    r"\[([^\]]+)\]\((https://github\.com/user-attachments/files/[^)\s]+)\)"
)
FILE_URL_NAME = re.compile(r"user-attachments/files/\d+/([^)\s]+)")
IMAGE = re.compile(r"user-attachments/assets/|!\[[^\]]*\]\(")
HEADING = re.compile(r"^### (.+)$", re.M)
RELEASE = re.compile(r"^## \[(\d+)\.(\d+)\.(\d+)\]", re.M)
SEMVER = re.compile(r"(?<![\w.])v?(\d+)\.(\d+)\.(\d+)\b", re.I)
COMMIT = re.compile(r"\b[0-9a-fA-F]{7,40}\b")
CRASH_WORD = re.compile(r"\bcrash(?:ed|es|ing)?\b", re.I)
CRASH_NEG = re.compile(
    r"(?i)(?:\bno|\bnot|\bcannot|\bwithout|n't|\bdont|\bdon't)\s*$"
)
CRASH_FILE = re.compile(r"(?i)(?<![\w-])crash-\d{8}-\d{6}\.log\b")
NSMBU_FILE = re.compile(r"(?i)(?<![\w-])nsmbu\.log\b")
SETUP_FILE = re.compile(r"(?i)(?<![\w-])setup(?:-window)?\.log\b")
JOB_FILE = re.compile(
    r"(?i)(?<![\w-])setup-(?:compile|translation)\.log\b|(?<![\w-])setup-(?:host|state)\.json\b"
)
ZIP_FILE = re.compile(r"(?i)\.zip\b")
SAVE_FILE = re.compile(r"(?i)(?<![\w-])slot\d*\.bin\b")
ANDROID = re.compile(r"(?i)\bandroid\b")


@dataclass
class Logs:
    blob: str
    files: int
    images: bool
    zip_file: bool
    short_paste: bool

    @property
    def crash(self) -> bool:
        return CRASH_FILE.search(self.blob) is not None

    @property
    def nsmbu(self) -> bool:
        return NSMBU_FILE.search(self.blob) is not None

    @property
    def setup(self) -> bool:
        return SETUP_FILE.search(self.blob) is not None

    @property
    def job(self) -> bool:
        return JOB_FILE.search(self.blob) is not None

    @property
    def named(self) -> bool:
        return self.crash or self.nsmbu or self.setup


def parse_sections(body: str) -> dict[str, str]:
    matches = list(HEADING.finditer(body))
    out: dict[str, str] = {}
    for i, match in enumerate(matches):
        start = match.end()
        end = matches[i + 1].start() if i + 1 < len(matches) else len(body)
        out[match.group(1).strip()] = body[start:end].strip()
    return out


def blank(value: str) -> bool:
    return value.strip().lower() in BLANK


def releases_of(changelog: str) -> list[tuple[int, int, int]]:
    found = []
    for match in RELEASE.finditer(changelog):
        found.append(tuple(int(part) for part in match.groups()))
    return found


def mentions_crash(text: str) -> bool:
    for match in CRASH_WORD.finditer(text):
        prefix = text[max(0, match.start() - 24) : match.start()]
        if CRASH_NEG.search(prefix):
            continue
        return True
    return False


def collect_logs(body: str, logs_text: str) -> Logs:
    names: list[str] = []
    files = 0
    for match in FILE_LINK.finditer(body):
        files += 1
        names.append(match.group(1))
    for match in FILE_URL_NAME.finditer(body):
        names.append(unquote(match.group(1)))
    blob = body + "\n" + "\n".join(names)
    text = logs_text.strip()
    note = IMAGE.sub(" ", text).strip()
    short = bool(note) and not blank(note) and len(note) < 800 and files == 0
    return Logs(
        blob=blob,
        files=files,
        images=IMAGE.search(body) is not None,
        zip_file=ZIP_FILE.search(blob) is not None,
        short_paste=short and CRASH_FILE.search(blob) is None
        and NSMBU_FILE.search(blob) is None
        and SETUP_FILE.search(blob) is None,
    )


def kind_of(issue: dict) -> str:
    labels = {item.get("name", "") for item in issue.get("labels") or []}
    sections = parse_sections(issue.get("body") or "")
    if "What would you like?" in sections and "Logs" not in sections:
        return "feature"
    if "Where you were" in sections or "in-game" in labels:
        return "in-game"
    if "setup" in labels or "Logs" in sections:
        return "setup"
    if "enhancement" in labels and "bug" not in labels:
        return "feature"
    return "other"


def version_status(value: str, releases: list[tuple[int, int, int]]) -> str | None:
    """Return a flag sentence, or None when the version is usable."""
    if SEMVER.search(value):
        major, minor, patch = (int(part) for part in SEMVER.search(value).groups())
        if len(releases) >= 3 and (major, minor, patch) < releases[2]:
            newest = ".".join(str(part) for part in releases[0])
            got = f"{major}.{minor}.{patch}"
            return (
                f"v{got} is more than two releases behind the latest (v{newest}). "
                f"Install the [latest release]({LATEST}), try again, and attach a new log from that run."
            )
        return None
    if COMMIT.search(value):
        return None
    return (
        "Write the version as a release such as v0.13.1, or as the commit from "
        "`git rev-parse --short HEAD`."
    )


def log_flags(kind: str, crash: bool, android: bool, logs: Logs) -> list[str]:
    if kind == "feature":
        return []
    flags: list[str] = []
    if crash and not logs.crash:
        if logs.nsmbu:
            line = (
                "This report describes a crash. "
                "`nsmbu.log` is the run log. "
                "Attach the newest `crash-<date>-<time>.log` as well."
            )
        else:
            line = (
                "This report describes a crash. "
                "Attach the newest `crash-<date>-<time>.log` from the logs folder."
            )
        if android:
            line += (
                " **Share log** includes `nsmbu.log` and the setup job logs. "
                "Copy the crash log from the Android logs folder."
            )
        flags.append(line)
        extras = []
        if logs.zip_file:
            extras.append("a zip")
        if logs.job:
            extras.append("the setup job files")
        if extras:
            flags.append("Also attached: " + " and ".join(extras) + ".")
        return flags
    if kind == "setup" and not logs.setup:
        line = (
            "Attach `setup.log`. "
            "On a portable install the file is `data/setup.log`. "
            "**Copy log** in the setup window copies it."
        )
        if android:
            line += " On Android, **Share log** in the setup app includes the setup job logs."
        if logs.job:
            line += (
                " `setup-compile.log`, `setup-translation.log`, `setup-host.json`, "
                "and `setup-state.json` are setup job files."
            )
        if logs.zip_file:
            line += " Open the attached zip and attach `setup.log` from inside it."
        flags.append(line)
        return flags
    if kind == "in-game" and not logs.nsmbu and not logs.crash:
        line = "Attach `nsmbu.log` from the logs folder."
        if logs.short_paste:
            line = "The Logs field has a short note. " + line
        if android:
            line += " On Android, **Share log** in the setup app includes that file."
        if logs.images and logs.files == 0:
            line += " A screenshot is in the issue. Add the log file too."
        if logs.zip_file:
            line += " Open the attached zip and attach `nsmbu.log` from inside it."
        flags.append(line)
        return flags
    if kind == "other" and not logs.named and logs.files == 0:
        line = "Attach the log file."
        if android:
            line += " On Android, use **Share log** in the setup app."
        flags.append(line)
    return flags


DETAIL_LOGS = (
    ("Performance", re.compile(r"\b(fps|slow|slower|stutter|lag|hitch|performance|framerate|frame rate)\b", re.I)),
    ("Graphics", re.compile(r"\b(graphics|texture|shader|flicker|invisible|pixelat\w*|black screen|render)\b", re.I)),
    ("Input", re.compile(r"\b(controller|button|gyro|rumble|stick|keyboard|input)\b", re.I)),
    ("Audio", re.compile(r"\b(sound|audio|music|voice|silent)\b", re.I)),
    ("Stalls", re.compile(r"\b(freeze|frozen|hang|hung|not responding)\b", re.I)),
)


def extra_log_note(story: str) -> str:
    boxes = [name for name, pattern in DETAIL_LOGS if pattern.search(story)]
    if not boxes:
        return ""
    names = ", ".join(f"**{name}**" for name in boxes)
    return (
        f"The next release adds log boxes under Settings, Debug, Logs. v0.13.1 does not have them. "
        f"After you install that release, turn on {names}. "
        "Play until the problem happens, then turn the box off. "
        "Attach the new `nsmbu.log` from that run. "
        "These logs slow the game and the file grows quickly. "
        f"The table is in [How to write an issue]({DOCS})."
    )


def build_reply(issue: dict, changelog: str) -> dict:
    body = issue.get("body") or ""
    title = issue.get("title") or ""
    sections = parse_sections(body)
    kind = kind_of(issue)
    releases = releases_of(changelog)
    logs = collect_logs(body, sections.get("Logs", ""))
    story = "\n".join(
        [
            title,
            sections.get("What happens", ""),
            sections.get("Steps to reproduce", ""),
        ]
    )
    if not sections:
        story = title + "\n" + body
    crash = mentions_crash(story)
    platform = "\n".join(
        [
            title,
            sections.get("Platform", ""),
            sections.get("Platform (if it matters)", ""),
        ]
    )
    android = ANDROID.search(platform) is not None
    flags: list[str] = []

    empty = []
    for name in REQUIRED.get(kind, []):
        value = sections.get(name, "")
        if name == "Game version" and value.strip().lower() == "not sure":
            continue
        if blank(value):
            empty.append(name)
    if empty:
        flags.append("Fill in these fields: " + ", ".join(empty) + ".")

    if kind in ("in-game", "setup") and not blank(sections.get("Version", "")):
        version_flag = version_status(sections["Version"], releases)
        if version_flag:
            flags.append(version_flag)

    game_version = sections.get("Game version", "")
    if game_version.strip().lower() == "not sure":
        flags.append(
            "Game version is Not sure. "
            "Name the dump when you can: USA 1.3.0, Europe 1.3.0, a base disc, or NSMBU + NSLU."
        )

    flags.extend(log_flags(kind, crash, android, logs))

    if SAVE_FILE.search(body):
        flags.append(
            "Remove the save state (`slotN.bin`). "
            "That file contains the game code and data. "
            "Write the world and the course instead."
        )

    if kind == "feature" and not flags:
        comment = (
            "Thanks for the idea. "
            f"[How to write an issue]({DOCS}) is the guide for a bug report. "
            "A feature request needs the idea.\n\n"
            f"{MARKER}\n"
        )
    elif not flags:
        comment = (
            "Thanks for the report. "
            "The version, the platform, the hardware, and a log file are in the issue.\n\n"
            f"[How to write an issue]({DOCS}) has this checklist and the log paths.\n\n"
            f"{MARKER}\n"
        )
    else:
        bullets = "\n".join(f"- {flag}" for flag in flags)
        comment = (
            "Thanks for the report. "
            f"[How to write an issue]({DOCS}) lists what a report needs, and where each log is saved.\n\n"
            "These items are still open:\n\n"
            f"{bullets}\n\n"
            "The **needs more info** label stays on this issue until you add them.\n\n"
            f"{MARKER}\n"
        )
    if kind != "feature":
        note = extra_log_note(story)
        if note:
            comment = comment.replace(f"{MARKER}\n", note + "\n\n" + f"{MARKER}\n")
    return {"comment": comment, "needs_more_info": bool(flags)}


def _form(fields: dict[str, str]) -> str:
    parts = []
    for name, value in fields.items():
        parts.append(f"### {name}\n\n{value}\n")
    return "\n".join(parts)


def _issue(title: str, body: str, labels: list[str]) -> dict:
    return {"title": title, "body": body, "labels": [{"name": name} for name in labels]}


SAMPLE_LOG = (
    "[crash-20261208-134322.log]"
    "(https://github.com/user-attachments/files/10/crash-20261208-134322.log)"
)
SAMPLE_NSMBU = (
    "[nsmbu.log](https://github.com/user-attachments/files/11/nsmbu.log)"
)
SAMPLE_SETUP = (
    "[setup.log](https://github.com/user-attachments/files/12/setup.log)"
)
SAMPLE_JOB = (
    "[setup-compile.log](https://github.com/user-attachments/files/13/setup-compile.log)"
)
SAMPLE_ZIP = "[Download.zip](https://github.com/user-attachments/files/14/Download.zip)"

CHANGELOG = """
## [Unreleased]

## [0.13.1] - 2026-12-09

## [0.13.0] - 2026-12-07

## [0.12.0] - 2026-11-29

## [0.11.1] - 2026-11-27
"""

IN_GAME = {
    "What happens": "Mario falls through the floor after the first ? block.",
    "Steps to reproduce": "1. Enter 1-1.\n2. Hit the first ? block.",
    "Where you were": "World 1-1, after the first ? block.",
    "Version": "v0.13.1",
    "Game version": "USA 1.3.0",
    "Platform": "Windows",
    "Hardware": "i5-8350U, Intel UHD, 16 GB",
    "Logs": SAMPLE_NSMBU,
}


def self_test() -> int:
    checks: list[tuple[str, dict, str | None, bool]] = []

    def expect(name: str, issue: dict, text: str | None, info: bool) -> None:
        checks.append((name, issue, text, info))

    expect(
        "complete play",
        _issue("Floor in 1-1", _form(IN_GAME), ["bug", "in-game"]),
        None,
        False,
    )
    crash_fields = dict(IN_GAME)
    crash_fields["What happens"] = "The game crashed after the ? block."
    crash_fields["Logs"] = SAMPLE_LOG
    expect(
        "complete crash",
        _issue("Crash in 1-1", _form(crash_fields), ["bug"]),
        None,
        False,
    )
    setup_fields = {
        "What happens": "Setup stops.",
        "Steps to reproduce": "1. Pick the dump.\n2. Start setup.",
        "Version": "v0.13.0",
        "Game version": "Europe 1.3.0",
        "Platform": "Windows",
        "Hardware": "Ryzen 5 5600, RTX 3060, 16 GB",
        "Logs": SAMPLE_SETUP,
    }
    expect(
        "complete setup",
        _issue("Setup stops", _form(setup_fields), ["bug", "setup"]),
        None,
        False,
    )
    empty_logs = dict(IN_GAME)
    empty_logs["Logs"] = "_No response_"
    expect(
        "empty log",
        _issue("Softlock", _form(empty_logs), ["bug", "in-game"]),
        "nsmbu.log",
        True,
    )
    play_crash = dict(IN_GAME)
    play_crash["What happens"] = "The game crashes on the world map."
    play_crash["Logs"] = SAMPLE_NSMBU
    expect(
        "crash wants crash log",
        _issue("World map crash", _form(play_crash), ["bug", "in-game"]),
        "crash-<date>-<time>.log",
        True,
    )
    no_crash = dict(IN_GAME)
    no_crash["What happens"] = "The game doesn't crash. It only runs slowly."
    expect(
        "does not crash",
        _issue("Slow", _form(no_crash), ["bug", "in-game"]),
        "Performance",
        False,
    )
    job = dict(setup_fields)
    job["Logs"] = SAMPLE_JOB
    job["What happens"] = "The game crashed after the latest update."
    expect(
        "job files on a crash",
        _issue("Crash after update", _form(job), ["bug", "setup"]),
        "setup job files",
        True,
    )
    setup_only = dict(setup_fields)
    setup_only["Logs"] = SAMPLE_JOB
    expect(
        "setup job files",
        _issue("Setup failed", _form(setup_only), ["bug", "setup"]),
        "setup.log",
        True,
    )
    save = dict(IN_GAME)
    save["Logs"] = SAMPLE_NSMBU + "\n[slot1.bin](https://github.com/user-attachments/files/15/slot1.bin)"
    expect(
        "save state",
        _issue("Need save", _form(save), ["bug", "in-game"]),
        "slotN.bin",
        True,
    )
    old = dict(IN_GAME)
    old["Version"] = "v0.9.1"
    expect(
        "old release",
        _issue("Old", _form(old), ["bug", "in-game"]),
        "v0.9.1 is more than two releases behind",
        True,
    )
    current = dict(IN_GAME)
    current["Version"] = "0.12.0"
    expect(
        "third newest release",
        _issue("Current enough", _form(current), ["bug", "in-game"]),
        None,
        False,
    )
    bad_ver = dict(IN_GAME)
    bad_ver["Version"] = "latest"
    expect(
        "vague version",
        _issue("Latest", _form(bad_ver), ["bug", "in-game"]),
        "v0.13.1",
        True,
    )
    commit = dict(IN_GAME)
    commit["Version"] = "7a6ad879"
    expect(
        "commit",
        _issue("From source", _form(commit), ["bug", "in-game"]),
        None,
        False,
    )
    unsure = dict(IN_GAME)
    unsure["Game version"] = "Not sure"
    expect(
        "dump not sure",
        _issue("Unsure dump", _form(unsure), ["bug", "in-game"]),
        "Game version is Not sure",
        True,
    )
    android = dict(IN_GAME)
    android["Platform"] = "Android"
    android["What happens"] = "The game crashed after the update."
    android["Logs"] = "_No response_"
    expect(
        "android crash",
        _issue("Android crash", _form(android), ["bug", "in-game"]),
        "Share log",
        True,
    )
    image = dict(IN_GAME)
    image["Logs"] = "![screen](https://github.com/user-attachments/assets/abc.png)"
    expect(
        "screenshot",
        _issue("Picture only", _form(image), ["bug", "in-game"]),
        "nsmbu.log",
        True,
    )
    paste = dict(IN_GAME)
    paste["Logs"] = "The file was not found."
    expect(
        "short paste",
        _issue("Paste", _form(paste), ["bug", "in-game"]),
        "short note",
        True,
    )
    zipped = dict(crash_fields)
    zipped["Logs"] = SAMPLE_ZIP
    expect(
        "zip",
        _issue("Crash zip", _form(zipped), ["bug", "in-game"]),
        "a zip",
        True,
    )
    feature = _issue(
        "Add a clock",
        _form({"What would you like?": "Show the time on the map."}),
        ["enhancement"],
    )
    expect("feature", feature, None, False)
    empty_feature = _issue(
        "Idea",
        _form({"What would you like?": "_No response_"}),
        ["enhancement"],
    )
    expect("empty feature", empty_feature, "What would you like?", True)

    failed = 0
    for name, issue, text, info in checks:
        result = build_reply(issue, CHANGELOG)
        comment = result["comment"]
        if MARKER not in comment:
            print(f"FAIL {name}: marker absent")
            failed += 1
        if result["needs_more_info"] != info:
            print(f"FAIL {name}: needs_more_info {result['needs_more_info']}")
            print(comment)
            failed += 1
        if text is None:
            if "These items are still open" in comment:
                print(f"FAIL {name}: unexpected flags\n{comment}")
                failed += 1
        elif text not in comment:
            print(f"FAIL {name}: {text!r} not in comment\n{comment}")
            failed += 1
        if name == "dump not sure" and "Fill in these fields: Game version" in comment:
            print(f"FAIL {name}: game version listed twice")
            failed += 1
        if name == "does not crash" and "crash-<date>" in comment:
            print(f"FAIL {name}: crash log requested")
            failed += 1
    if failed:
        print(f"{failed} checks failed")
        return 1
    print(f"{len(checks)} checks passed")
    return 0


def main(argv: list[str]) -> int:
    if len(argv) >= 2 and argv[1] == "--self-test":
        return self_test()
    if len(argv) != 3:
        print("usage: issue_reply.py <event.json> <CHANGELOG.md>", file=sys.stderr)
        print("       issue_reply.py --self-test", file=sys.stderr)
        return 2
    with open(argv[1], encoding="utf-8") as handle:
        event = json.load(handle)
    with open(argv[2], encoding="utf-8") as handle:
        changelog = handle.read()
    json.dump(build_reply(event["issue"], changelog), sys.stdout)
    sys.stdout.write("\n")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
