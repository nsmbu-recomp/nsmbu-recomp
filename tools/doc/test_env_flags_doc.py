#!/usr/bin/env python3
"""CI check: env.h flags match tools/doc/env_flags_doc.py descriptions."""

from __future__ import annotations

import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

from env_flags_doc import DESCRIPTIONS, OUT, parse_flags  # noqa: E402


def main() -> int:
    flags = parse_flags()
    names = {f.name for f in flags}
    if names != set(DESCRIPTIONS):
        missing = sorted(names - set(DESCRIPTIONS))
        stale = sorted(set(DESCRIPTIONS) - names)
        if missing:
            print("Missing descriptions:", ", ".join(missing))
        if stale:
            print("Stale descriptions:", ", ".join(stale))
        return 1

    if not OUT.is_file():
        print(f"missing {OUT}")
        return 1

    before = OUT.read_text(encoding="utf-8")
    gen = subprocess.run(
        [sys.executable, str(ROOT / "tools/doc/env_flags_doc.py")],
        cwd=ROOT,
        check=False,
        capture_output=True,
        text=True,
    )
    if gen.returncode != 0:
        print(gen.stdout, gen.stderr)
        return gen.returncode
    after = OUT.read_text(encoding="utf-8")
    if before != after:
        print("docs/developer/env-flags.md is out of date; run: python3 tools/doc/env_flags_doc.py")
        return 1

    for name in names:
        if f"`{name}`" not in before:
            print(f"doc missing row for {name}")
            return 1

    print(f"env_flags_doc ok ({len(names)} flags)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())