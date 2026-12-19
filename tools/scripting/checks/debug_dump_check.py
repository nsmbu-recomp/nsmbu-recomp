#!/usr/bin/env python3
"""Open 1-1, write debug.txt via the L-key dump path, print the path, close."""
import os
import sys

import nsmbu


def in_course(status):
    full = nsmbu.exchange({"cmd": "status"})
    return status.pack == "1-1" and bool(full.get("course")) and bool(full.get("area"))

nsmbu.open("1-1")
nsmbu.wait(lambda status: in_course(status), timeout=120)
path = nsmbu.debug_dump()
if not path or not os.path.isfile(path):
    raise nsmbu.GameError(f"debug dump missing: {path!r}")
if "/logs/debug.txt" not in path.replace("\\", "/"):
    raise nsmbu.GameError(f"debug dump not in logs folder: {path!r}")
with open(path, encoding="utf-8") as f:
    text = f.read()
for needle in ("# NSMBU debug dump", "scene:", "pack:", "## Player", "## Actors", "course_file:"):
    if needle not in text:
        raise nsmbu.GameError(f"debug.txt missing {needle!r}")
print(path)
print(text[:1600])
nsmbu.close()
