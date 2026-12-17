#!/usr/bin/env python3
"""Normalize a release-workflow platforms list.

Empty or "all" means every family. Names are macos, linux, windows, android
(aliases: mac, osx, win, apk). Output is KEY=value lines for $GITHUB_OUTPUT.
"""
from __future__ import annotations

import argparse
import re
import sys

KNOWN = ("macos", "linux", "windows", "android")
ALIASES = {"mac": "macos", "osx": "macos", "win": "windows", "apk": "android"}


def normalize(raw: str | None) -> tuple[str, ...]:
    text = (raw or "").strip().lower()
    if not text or text == "all":
        return KNOWN
    seen: list[str] = []
    for part in re.split(r"[,;\s]+", text):
        if not part:
            continue
        name = ALIASES.get(part, part)
        if name not in KNOWN:
            raise ValueError("unknown platform %r (want macos, linux, windows, android, or all)" % part)
        if name not in seen:
            seen.append(name)
    if not seen:
        raise ValueError("no platforms in %r" % raw)
    return tuple(name for name in KNOWN if name in seen)


def github_output(raw: str | None) -> str:
    chosen = set(normalize(raw))
    lines = ["%s=%s" % (name, "true" if name in chosen else "false") for name in KNOWN]
    lines.append("platforms=%s" % ",".join(name for name in KNOWN if name in chosen))
    return "\n".join(lines) + "\n"


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("platforms", nargs="?", default="", help="all, or a list such as android")
    args = parser.parse_args(argv)
    try:
        sys.stdout.write(github_output(args.platforms))
    except ValueError as err:
        print("error: %s" % err, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
