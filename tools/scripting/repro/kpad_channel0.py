"""1 Player still feeds A to KPAD channel 0.

    nsmbu-agent py -s reprokpad repro/kpad_channel0.py

Boots GamePad only, picks 1 Player, and presses A on the world map.
The log must keep KPAD channel 0 quiet while the role is GamePad player.
The script exits 1 when channel 0 still reports that A press.
"""

import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPTS = os.path.dirname(HERE)
CLI_DIR = os.path.join(os.path.dirname(SCRIPTS), "cli")
if CLI_DIR not in sys.path:
    sys.path.insert(0, CLI_DIR)
if HERE not in sys.path:
    sys.path.insert(0, HERE)

import nsmbu
from _gamepad import (
    boot_gamepad,
    last_role,
    pad_lines,
    raw_status,
    shot,
    tmpdir,
    wait_map,
)

OUT = tmpdir.path("repro-kpad-channel0")


def channel0_presses_after_gamepad():
    path = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "logs", "nsmbu.log")
    hits = []
    gamepad = False
    if not os.path.isfile(path):
        return hits
    with open(path, encoding="utf-8", errors="replace") as fh:
        for line in fh:
            line = line.rstrip()
            if "[pad] role GamePad player" in line:
                gamepad = True
            elif "[pad] role Boost Mode" in line:
                gamepad = False
            elif gamepad and "[pad] kpad channel 0 press " in line:
                hits.append(line)
    return hits


try:
    boot_gamepad(OUT, "one")
    st = wait_map()
    print(f"map node={st.get('node_name')}", flush=True)
    shot(OUT, "map-drc.png", True)
    shot(OUT, "map-tv.png", False)
    print(last_role(), flush=True)
    nsmbu.press("A", frames=12)
    time.sleep(0.8)
    shot(OUT, "after-a-drc.png", True)
    hits = channel0_presses_after_gamepad()
    print("pad log:", flush=True)
    for line in pad_lines(30):
        print(line, flush=True)
    print(f"status {raw_status()}", flush=True)
    if hits:
        print("BUG: 1 Player still delivers host buttons on KPAD channel 0", flush=True)
        for line in hits[-8:]:
            print(f"BUG {line}", flush=True)
        raise SystemExit("KPAD channel 0 still reads player 0 during 1 Player")
    print("KPAD channel 0 stayed quiet during 1 Player", flush=True)
except BaseException:
    try:
        nsmbu.close()
    except Exception as exc:
        print(f"close failed: {exc}", flush=True)
    raise
else:
    nsmbu.close()