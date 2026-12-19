"""Boost Mode GamePad course pane on Meteor Moat.

    nsmbu-agent py -s reproboost repro/gamepad_boost_pane.py

Boots GamePad only, picks 1-5 Players so the GamePad is Boost Mode,
opens Meteor Moat (8-1), and leaves to that node. A on that node must
open the parchment course pane. The script exits 1 when A opens Map
View or Items, or when the pane stays missing.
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
    hud_up,
    last_role,
    leave_to_moat,
    looks_like_course,
    looks_like_items,
    looks_like_map_view,
    pad_lines,
    pane_up,
    raw_status,
    shot,
    tmpdir,
    wait_map,
)

OUT = tmpdir.path("repro-boost-pane")


def describe(tag, im):
    st = raw_status()
    print(
        f"{tag} hud={int(hud_up(im))} pane={int(pane_up(im))} "
        f"mapview={int(looks_like_map_view(im))} items={int(looks_like_items(im))} "
        f"course={int(looks_like_course(im))} node={st.get('node_name')} "
        f"pack={st.get('pack')} scene={st.get('scene')}",
        flush=True,
    )


def leave_map_view(im):
    if not looks_like_map_view(im):
        return im
    nsmbu.touch(0.82, 0.90, frames=20)
    time.sleep(0.8)
    _path, im = shot(OUT, "map-view-left.png", True)
    if looks_like_map_view(im):
        nsmbu.press("B", frames=12)
        time.sleep(0.8)
        _path, im = shot(OUT, "map-view-left-b.png", True)
    return im


def catch_after_a():
    nsmbu.press("A", frames=8)
    last = None
    for i in range(24):
        time.sleep(0.15)
        path, im = shot(OUT, f"after-a-{i:02d}.png", True)
        describe(f"after-a-{i:02d}", im)
        last = (path, im)
        if pane_up(im) or looks_like_course(im) or looks_like_items(im):
            shot(OUT, f"after-a-{i:02d}-tv.png", False)
            return path, im
        if looks_like_map_view(im) and i >= 8:
            shot(OUT, f"after-a-{i:02d}-tv.png", False)
            return path, im
    if last:
        shot(OUT, "after-a-last-tv.png", False)
        return last
    raise SystemExit("no GamePad frame after A")


try:
    boot_gamepad(OUT, "boost")
    boot = wait_map()
    print(f"boot map node={boot.get('node_name')}", flush=True)
    _path, boot_im = shot(OUT, "boot-map-drc.png", True)
    describe("boot-map", boot_im)
    leave_map_view(boot_im)
    leave_to_moat(OUT)
    _path, moat = shot(OUT, "moat-drc.png", True)
    shot(OUT, "moat-tv.png", False)
    describe("moat", moat)
    print(last_role(), flush=True)
    moat = leave_map_view(moat)
    path, im = catch_after_a()
    print("pad log:", flush=True)
    for line in pad_lines(24):
        print(line, flush=True)
    if pane_up(im):
        print(f"course pane shot {path}", flush=True)
        print("Boost Mode GamePad course pane opened", flush=True)
    elif looks_like_course(im) or (not hud_up(im) and not pane_up(im)):
        print("BUG: A on Meteor Moat skipped the GamePad course pane", flush=True)
        raise SystemExit("A on Meteor Moat skipped the GamePad course pane")
    elif looks_like_map_view(im):
        print("BUG: A on Meteor Moat opened Map View instead of the GamePad course pane", flush=True)
        raise SystemExit("A on Meteor Moat opened Map View instead of the GamePad course pane")
    elif looks_like_items(im):
        print("BUG: A on Meteor Moat opened Items instead of the GamePad course pane", flush=True)
        raise SystemExit("A on Meteor Moat opened Items instead of the GamePad course pane")
    else:
        print("BUG: A on Meteor Moat did not open the GamePad course pane", flush=True)
        raise SystemExit("A on Meteor Moat did not open the GamePad course pane")
except BaseException:
    try:
        nsmbu.close()
    except Exception as exc:
        print(f"close failed: {exc}", flush=True)
    raise
else:
    nsmbu.close()