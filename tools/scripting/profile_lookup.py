#!/usr/bin/env python3
"""Print actor profile rows by id (from actor_profiles.json)."""
import sys

import nsmbu.profiles as profiles


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: profile_lookup.py ID [ID ...]", file=sys.stderr)
        return 2
    for arg in sys.argv[1:]:
        try:
            pid = int(arg, 0)
        except ValueError:
            print(f"bad id {arg!r}", file=sys.stderr)
            return 2
        row = profiles.profile_row(pid)
        if not row:
            print(f"{pid}\t?")
            continue
        name = profiles.profile_name(pid) or ""
        print(f"{pid}\t{row.get('symbol', '')}\t{name}\t{row.get('group', '')}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())