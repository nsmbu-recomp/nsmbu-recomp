"""Catch the GamePad course pane on the presented window.

    nsmbu-agent py -s gp1p probes/gamepad/gamepad_pane_present.py

The game must already be in 8-1 or on Meteor Moat. This script leaves
the course when needed, presses A on Meteor Moat, and dumps the GamePad
scan. The window capture is a separate import of the live window.
"""

import os
import subprocess
import sys
import time

from PIL import Image

import nsmbu

sys.path.insert(0, os.path.join(nsmbu.ROOT, "tools", "lib"))
import tmpdir

OUT = tmpdir.path("gamepad-pane-present")


def raw_status():
    return nsmbu.exchange({"cmd": "status"})


def open_png(path, timeout=8):
    deadline = time.monotonic() + timeout
    last = None
    while time.monotonic() < deadline:
        try:
            im = Image.open(path)
            im.load()
            return im
        except Exception as exc:
            last = exc
            time.sleep(0.05)
    raise SystemExit(f"unreadable shot {path}: {last}")


def shot(name, drc=True):
    path = os.path.join(OUT, name)
    if os.path.isfile(path):
        os.remove(path)
    nsmbu.exchange({"cmd": "screenshot", "path": path, "drc": drc, "ahead": 1})
    im = open_png(path)
    print(f"shot {path} {im.size[0]}x{im.size[1]} drc={int(drc)}", flush=True)
    return path, im


def wait_map(timeout=90):
    deadline = time.monotonic() + timeout
    while True:
        st = raw_status()
        nsmbu.pulse(st)
        if st.get("map") and st.get("node_name") and not st.get("map_lock"):
            time.sleep(1.0)
            return st
        if time.monotonic() >= deadline:
            raise SystemExit(f"timeout waiting for map: {st}")
        time.sleep(0.25)


def ice_right(im):
    rgb = im.convert("RGB")
    w, h = rgb.size
    ice = 0
    n = 0
    for y in range(int(h * 0.08), int(h * 0.38), 3):
        for x in range(int(w * 0.91), int(w * 0.995), 2):
            r, g, b = rgb.getpixel((x, y))
            n += 1
            if b > r + 15 and b > 140 and g > 110:
                ice += 1
    return ice / max(n, 1)


def parchment(im):
    rgb = im.convert("RGB")
    w, h = rgb.size
    pale = 0
    n = 0
    for y in range(int(h * 0.28), int(h * 0.50), 5):
        for x in range(int(w * 0.22), int(w * 0.70), 5):
            r, g, b = rgb.getpixel((x, y))
            n += 1
            if r > 190 and g > 185 and b > 170 and abs(r - g) < 35:
                pale += 1
    return pale / max(n, 1)

os.makedirs(OUT, exist_ok=True)
nsmbu.open()
st = raw_status()
print(st.get("line") or st, flush=True)
if st.get("course") and st.get("area") and not st.get("map"):
    nsmbu.leave()
st = wait_map()
print(f"map node={st.get('node_name')} lock={st.get('map_lock')}", flush=True)
shot("moat-drc.png", True)
shot("moat-tv.png", False)
print("press A", flush=True)
nsmbu.press("A", frames=8)
for i in range(24):
    time.sleep(0.08)
    _p, im = shot(f"pane-{i:02d}.png", True)
    ice = ice_right(im)
    pale = parchment(im)
    print(f"pane {i:02d} ice={ice:.3f} pale={pale:.3f}", flush=True)
    if pale >= 0.25 or ice >= 0.15:
        shot(f"pane-{i:02d}-tv.png", False)
        win = os.path.join(OUT, f"pane-{i:02d}-window.png")
        subprocess.run(
            ["import", "-window", "New Super Mario Bros. U [gp1p]", win],
            check=False,
        )
        print("PANE_HIT", i, win, flush=True)
        time.sleep(0.4)
        subprocess.run(
            ["import", "-window", "New Super Mario Bros. U [gp1p]",
             os.path.join(OUT, f"pane-{i:02d}-window-b.png")],
            check=False,
        )
        raise SystemExit(0)
raise SystemExit("course pane did not appear")
