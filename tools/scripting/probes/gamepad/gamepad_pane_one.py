"""1 Player GamePad course pane on Meteor Moat.

    nsmbu-agent py -s gp1p probes/gamepad/gamepad_pane_one.py

Boots GamePad only at 1440p, picks 1 Player, opens 8-1, leaves to
Meteor Moat, and presses A. The GamePad course pane must cover the
right side. The check fails when title-screen ice stays in a right
strip, or when the pane stops short of the right edge.
"""

import os
import sys

import nsmbu
import tmpdir

REPRO = os.path.join(nsmbu.ROOT, "tools", "scripting", "repro")
if REPRO not in sys.path:
    sys.path.insert(0, REPRO)

from _gamepad import boot_gamepad, shot, wait_course, wait_map

OUT = tmpdir.path("gamepad-pane-one")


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


def pane_right_gap(im):
    rgb = im.convert("RGB")
    w, h = rgb.size
    y0, y1 = int(h * 0.30), int(h * 0.48)
    last = None
    for x in range(w):
        pale = 0
        n = 0
        for y in range(y0, y1, 2):
            r, g, b = rgb.getpixel((x, y))
            n += 1
            if r > 180 and g > 175 and b > 160:
                pale += 1
        if pale / max(n, 1) >= 0.45:
            last = x
    if last is None:
        return None, w, 1.0
    gap = w - 1 - last
    return last, gap, gap / float(w)


def report(tag, im):
    ice = ice_right(im)
    pale = parchment(im)
    dark = dark_curtain(im)
    edge, gap, frac = pane_right_gap(im)
    st = nsmbu.status()
    print(
        f"{tag} ice={ice:.3f} pale={pale:.3f} dark={dark:.3f} "
        f"edge={edge} gap={gap} frac={frac:.3f} node={st.node_name} "
        f"scene={st.scene} course={st.course}",
        flush=True,
    )
    w, h = im.size
    im.crop((int(w * 0.82), 0, w, h)).save(os.path.join(OUT, f"{tag}-right.png"))
    return ice, pale, dark, frac


def catch_pane(tag="pane"):
    nsmbu.press("A", frames=8)
    hit = None
    for i in range(20):
        nsmbu.wait_frames(6)
        _p, im = shot(OUT, f"{tag}-{i:02d}.png", True)
        ice, pale, dark, frac = report(f"{tag}-{i:02d}", im)
        if pale >= 0.30 or ice >= 0.15 or (dark >= 0.35 and pale < 0.10):
            if dark >= 0.70 and pale < 0.10 and ice < 0.15:
                continue
            hit = (i, im, ice, pale, dark, frac)
            shot(OUT, f"{tag}-{i:02d}-tv.png", False)
            break
    return hit


os.makedirs(OUT, exist_ok=True)
boot_gamepad(OUT, "one", title_shots=True)
boot = wait_map()
print(f"boot map node={boot.node_name}", flush=True)
shot(OUT, "boot-map-drc.png", True)
nsmbu.goto("8-1")
wait_course("8-1")
shot(OUT, "course-drc.png", True)
nsmbu.leave()
st = wait_map()
print(f"moat node={st.node_name} lock={st.map_lock}", flush=True)
_p, im = shot(OUT, "moat-drc.png", True)
shot(OUT, "moat-tv.png", False)
report("moat", im)
print("press Minus", flush=True)
nsmbu.press("Minus", frames=16)
nsmbu.wait_frames(60)
_p, im = shot(OUT, "minus-drc.png", True)
report("minus", im)
print("press Minus again", flush=True)
nsmbu.press("Minus", frames=16)
nsmbu.wait_frames(60)
_p, im = shot(OUT, "minus-2-drc.png", True)
report("minus-2", im)
hit = catch_pane("pane")
if hit is None:
    print("press A again for the course curtain", flush=True)
    hit = catch_pane("curtain")
if hit is None:
    raise SystemExit("course pane did not appear after A")
i, im, ice, pale, dark, frac = hit
print(
    f"pane pane-{i:02d} ice={ice:.3f} pale={pale:.3f} dark={dark:.3f} frac={frac:.3f}",
    flush=True,
)
if im.size[0] < 1600:
    raise SystemExit(f"GamePad scan too small {im.size}")
if ice >= 0.15:
    raise SystemExit(f"GamePad course pane leaves a right-side ice strip ({ice:.1%})")
if pale >= 0.30 and frac >= 0.04:
    raise SystemExit(f"GamePad course pane leaves a right-side gap ({frac:.1%})")
if pale < 0.30 and dark < 0.35:
    raise SystemExit("GamePad scan is not the course pane")
print("GamePad course pane covers the right side", flush=True)