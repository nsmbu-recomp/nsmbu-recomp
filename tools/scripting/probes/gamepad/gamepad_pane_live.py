"""Probe the live GamePad map for the parchment course pane.

    nsmbu-agent py -s gppane probes/gamepad/gamepad_pane_live.py

The game must already be on the world map. This script leaves that game
open. It dumps the GamePad scan after Minus, a course touch, and a move
to Meteor Moat.
"""

import os
import sys
import time

from PIL import Image

import nsmbu

sys.path.insert(0, os.path.join(nsmbu.ROOT, "tools", "lib"))
import tmpdir

OUT = tmpdir.path("gamepad-pane-live")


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
            time.sleep(0.1)
    raise SystemExit(f"unreadable shot {path}: {last}")


def shot(name, drc=True):
    path = os.path.join(OUT, name)
    if os.path.isfile(path):
        os.remove(path)
    nsmbu.exchange({"cmd": "screenshot", "path": path, "drc": drc})
    im = open_png(path)
    print(f"shot {path} {im.size[0]}x{im.size[1]} drc={int(drc)}", flush=True)
    return path, im


def parchment(im):
    rgb = im.convert("RGB")
    w, h = rgb.size
    pale = 0
    n = 0
    for y in range(int(h * 0.28), int(h * 0.55), 6):
        for x in range(int(w * 0.20), int(w * 0.70), 6):
            r, g, b = rgb.getpixel((x, y))
            n += 1
            if r > 200 and g > 200 and b > 190 and abs(r - g) < 30:
                pale += 1
    return pale / max(n, 1)


def ice_right(im):
    rgb = im.convert("RGB")
    w, h = rgb.size
    ice = 0
    n = 0
    for y in range(int(h * 0.10), int(h * 0.40), 4):
        for x in range(int(w * 0.91), int(w * 0.99), 3):
            r, g, b = rgb.getpixel((x, y))
            n += 1
            if b > r + 15 and b > 140 and g > 120:
                ice += 1
    return ice / max(n, 1)


def dump(tag):
    path, im = shot(f"{tag}-drc.png", True)
    shot(f"{tag}-tv.png", False)
    w, h = im.size
    im.crop((int(w * 0.85), 0, w, h)).save(os.path.join(OUT, f"{tag}-drc-right.png"))
    st = raw_status()
    print(
        f"{tag} parchment={parchment(im):.3f} ice={ice_right(im):.3f} "
        f"node={st.get('node_name')} scene={st.get('scene')} map={st.get('map')}",
        flush=True,
    )
    return path, im


def wait_map(timeout=90):
    deadline = time.monotonic() + timeout
    while True:
        st = raw_status()
        nsmbu.pulse(st)
        if st.get("map") and st.get("node_name") and not st.get("map_lock"):
            time.sleep(1.2)
            return st
        if time.monotonic() >= deadline:
            raise SystemExit(f"timeout waiting for map: {st}")
        time.sleep(0.25)

os.makedirs(OUT, exist_ok=True)
nsmbu.open()
st = raw_status()
print(f"attach node={st.get('node_name')} scene={st.get('scene')}", flush=True)
dump("start")
print("press Minus", flush=True)
nsmbu.press("Minus", frames=16)
time.sleep(1.2)
dump("after-minus")
print("press Minus again", flush=True)
nsmbu.press("Minus", frames=16)
time.sleep(1.2)
dump("after-minus-2")
print("touch course node", flush=True)
nsmbu.touch(0.50, 0.48, frames=20)
time.sleep(1.2)
dump("after-touch")
print("goto Meteor Moat", flush=True)
nsmbu.goto("8-1")
deadline = time.monotonic() + 90
while time.monotonic() < deadline:
    st = raw_status()
    nsmbu.pulse(st)
    if st.get("pack") == "8-1" and st.get("course") and st.get("area"):
        time.sleep(1.0)
        break
    time.sleep(0.25)
else:
    raise SystemExit(f"timeout waiting for 8-1: {raw_status()}")
dump("course")
nsmbu.leave()
wait_map()
dump("moat")
print("touch Meteor Moat node", flush=True)
nsmbu.touch(0.50, 0.48, frames=20)
time.sleep(1.2)
dump("moat-touch")
print("press A on Meteor Moat", flush=True)
nsmbu.press("A", frames=16)
time.sleep(1.2)
dump("moat-a")
