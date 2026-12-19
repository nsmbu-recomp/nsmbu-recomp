#!/usr/bin/env python3
"""Print actor profile rows by id (from actor_profiles.json)."""
import os
import sys

CLI_DIR = os.path.join(
    os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))),
    "cli",
)
if CLI_DIR not in sys.path:
    sys.path.insert(0, CLI_DIR)

import nsmbu.profiles as profiles

if len(sys.argv) < 2:
    print("usage: profile_lookup.py ID [ID ...]", file=sys.stderr)
    raise SystemExit(2)
for arg in sys.argv[1:]:
    try:
        pid = int(arg, 0)
    except ValueError:
        print(f"bad id {arg!r}", file=sys.stderr)
        raise SystemExit(2)
    row = profiles.profile_row(pid)
    if not row:
        print(f"{pid}\t?")
        continue
    name = profiles.profile_name(pid) or ""
    print(f"{pid}\t{row.get('symbol', '')}\t{name}\t{row.get('group', '')}")
