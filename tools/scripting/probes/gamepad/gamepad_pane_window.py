"""Dump GamePad scan and TV scan from the live gp1p nsmbu.

    nsmbu-agent py -s gp1p probes/gamepad/gamepad_pane_window.py
"""

import os
import sys
import time

from PIL import Image

import nsmbu

sys.path.insert(0, os.path.join(nsmbu.ROOT, "tools", "lib"))
import tmpdir

OUT = tmpdir.path("gamepad-pane-present")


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
    return im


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

os.makedirs(OUT, exist_ok=True)
nsmbu.open()
print(nsmbu.status(), flush=True)
tag = sys.argv[1] if len(sys.argv) > 1 else "now"
drc = shot(f"{tag}-drc.png", True)
tv = shot(f"{tag}-tv.png", False)
print(f"{tag} drc ice={ice_right(drc):.3f} tv ice={ice_right(tv):.3f}", flush=True)
