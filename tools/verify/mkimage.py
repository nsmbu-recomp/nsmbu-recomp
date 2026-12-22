#!/usr/bin/env python3
"""Dump the RPX loaded sections for the harness.

Generated inputs read constants from this image. The file is game data.
Keep it under build/.

usage: mkimage.py game/usa-1.3.0/code/red-pro2.rpx build/verify/image.bin
"""
import os
import struct
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "recomp"))
from rpx import Rpx

# PROGBITS, NOBITS (.bss), RPL import tables.
LOAD = {1, 8, 0x80000002}

r = Rpx(sys.argv[1])
os.makedirs(os.path.dirname(os.path.abspath(sys.argv[2])), exist_ok=True)
spans = []
for s in r.sections:
    if not s.addr or not s.size or s.type not in LOAD:
        continue
    blob = s.data if s.data else bytes(s.size)
    if len(blob) < s.size:
        blob = blob + bytes(s.size - len(blob))
    elif len(blob) > s.size:
        blob = blob[:s.size]
    spans.append((s.addr, blob, s.name))
spans.sort()
with open(sys.argv[2], "wb") as f:
    for addr, blob, name in spans:
        f.write(struct.pack("<II", addr, len(blob)))
        f.write(blob)
        print("%-20s %08X %8X" % (name, addr, len(blob)))
