"""Catch the GamePad course pane on the live Meteor Moat map.

    nsmbu-agent py -s gppane probes/gamepad/gamepad_pane_catch.py

The game must already be on the world map. This script leaves that game
open. It dumps the GamePad scan before A, then dumps again while the
course pane is up.
"""

import os
import sys
import time

from PIL import Image

import nsmbu

sys.path.insert(0, os.path.join(nsmbu.ROOT, "tools", "lib"))
import tmpdir

OUT = tmpdir.path("gamepad-pane-catch")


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
    for y in range(int(h * 0.30), int(h * 0.52), 5):
        for x in range(int(w * 0.22), int(w * 0.70), 5):
            r, g, b = rgb.getpixel((x, y))
            n += 1
            if r > 190 and g > 185 and b > 170 and abs(r - g) < 35:
                pale += 1
    return pale / max(n, 1)


def dark_curtain(im):
    rgb = im.convert("RGB")
    w, h = rgb.size
    dark = 0
    n = 0
    for y in range(int(h * 0.40), int(h * 0.62), 5):
        for x in range(int(w * 0.25), int(w * 0.75), 5):
            r, g, b = rgb.getpixel((x, y))
            n += 1
            if r < 90 and g < 70 and b < 50:
                dark += 1
    return dark / max(n, 1)


def seam_x(im):
    rgb = im.convert("RGB")
    w, h = rgb.size
    y = int(h * 0.62)
    best = None
    best_d = 0
    for x in range(int(w * 0.80), int(w * 0.98)):
        a = rgb.getpixel((x - 1, y))
        b = rgb.getpixel((x, y))
        d = sum(abs(a[i] - b[i]) for i in range(3))
        if d > best_d:
            best_d = d
            best = x
    return best, best_d, (best / float(w) if best else None)


def report(tag, im):
    ice = ice_right(im)
    pale = parchment(im)
    dark = dark_curtain(im)
    x, d, frac = seam_x(im)
    st = raw_status()
    print(
        f"{tag} ice={ice:.3f} pale={pale:.3f} dark={dark:.3f} "
        f"seam={x} d={d} frac={frac} node={st.get('node_name')} "
        f"scene={st.get('scene')} course={st.get('course')} lock={st.get('map_lock')}",
        flush=True,
    )
    w, h = im.size
    im.crop((int(w * 0.82), 0, w, h)).save(os.path.join(OUT, f"{tag}-right.png"))
    return ice, pale, dark

os.makedirs(OUT, exist_ok=True)
nsmbu.open()
st = raw_status()
print(f"attach {st}", flush=True)
_p, im = shot("before-drc.png", True)
shot("before-tv.png", False)
report("before", im)

print("press B to leave Map View or menus", flush=True)
nsmbu.press("B", frames=12)
time.sleep(0.8)
_p, im = shot("after-b-drc.png", True)
report("after-b", im)

print("press A for the course pane", flush=True)
nsmbu.press("A", frames=8)
hit = None
for i in range(16):
    time.sleep(0.12)
    _p, im = shot(f"a-{i:02d}-drc.png", True)
    ice, pale, dark = report(f"a-{i:02d}", im)
    if pale >= 0.35 or dark >= 0.35 or ice >= 0.15:
        hit = (i, im, ice, pale, dark)
        shot(f"a-{i:02d}-tv.png", False)
        break
if hit is None:
    raise SystemExit("course pane did not appear after A")
i, im, ice, pale, dark = hit
print(f"pane frame a-{i:02d} ice={ice:.3f} pale={pale:.3f} dark={dark:.3f}", flush=True)
if ice >= 0.15:
    raise SystemExit(f"GamePad course pane leaves a right-side ice strip ({ice:.1%})")
print("caught course pane", flush=True)
