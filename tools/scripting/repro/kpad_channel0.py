"""1 Player still feeds A to KPAD channel 0.

    nsmbu-agent py -s reprokpad repro/kpad_channel0.py

Boots GamePad only, picks 1 Player, and presses A on the world map.
The log must keep KPAD channel 0 quiet while the role is GamePad player.
The script exits 1 when channel 0 still reports that A press.
"""

import os

import nsmbu
from _gamepad import (
    boot_gamepad,
    last_role,
    pad_lines,
    session_log,
    shot,
    tmpdir,
    wait_hud,
    wait_map,
)

OUT = tmpdir.path("repro-kpad-channel0")


def channel0_presses_after_gamepad():
    path = session_log()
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
    print(f"map node={st.node_name}", flush=True)
    wait_hud(OUT, "map")
    shot(OUT, "map-drc.png", True)
    shot(OUT, "map-tv.png", False)
    print(last_role(), flush=True)
    nsmbu.press("A", frames=12)
    nsmbu.wait_frames(48)
    shot(OUT, "after-a-drc.png", True)
    hits = channel0_presses_after_gamepad()
    print("pad log:", flush=True)
    for line in pad_lines(30):
        print(line, flush=True)
    print(f"status {nsmbu.status()}", flush=True)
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