"""GamePad course pane on Meteor Moat.

    nsmbu-agent py -s gpui probes/gamepad/gamepad_ui_overlay.py

Boots GamePad only at 1440p, picks 1-5 Players so the GamePad is Boost
Mode, opens 8-1, and leaves to Meteor Moat. A on that node should show
the GamePad course pane across the picture. The check fails when that
pane is missing, or when a strip of another picture stays visible past
the pane on the right.
"""

import os
import sys
import time

import nsmbu
import tmpdir

REPRO = os.path.join(nsmbu.ROOT, "tools", "scripting", "repro")
if REPRO not in sys.path:
    sys.path.insert(0, REPRO)

from _gamepad import (
    looks_like_cards,
    looks_like_count,
    looks_like_ok,
    open_game,
    press_a,
    reach_cards,
    session_log,
    shot,
    wait_course,
    wait_map,
    wait_map_after_cards,
    write_boot_settings,
)

OUT = tmpdir.path("gamepad-ui")


def parchment_pixel(rgb):
    r, g, b = rgb
    return r > 190 and g > 190 and b > 180 and abs(r - g) < 25 and abs(g - b) < 30


def pane_up(im):
    rgb = im.convert("RGB")
    w, h = rgb.size
    samples = []
    for y in range(int(h * 0.42), int(h * 0.58), 8):
        for x in range(int(w * 0.38), int(w * 0.62), 8):
            samples.append(rgb.getpixel((x, y)))
    if not samples:
        return False
    bright = sum(1 for p in samples if parchment_pixel(p))
    return bright / len(samples) >= 0.55


def parchment_right(im):
    rgb = im.convert("RGB")
    w, h = rgb.size
    y0, y1 = int(h * 0.40), int(h * 0.55)
    last = None
    for x in range(w):
        parch = 0
        n = 0
        for y in range(y0, y1, 2):
            n += 1
            if parchment_pixel(rgb.getpixel((x, y))):
                parch += 1
        if parch / max(n, 1) >= 0.50:
            last = x
    return last


def looks_like_map_view(im):
    rgb = im.convert("RGB")
    w, h = rgb.size
    blue = 0
    n = 0
    for y in range(int(h * 0.86), int(h * 0.96), 4):
        for x in range(int(w * 0.62), int(w * 0.96), 4):
            r, g, b = rgb.getpixel((x, y))
            n += 1
            if b > r + 40 and b > g + 20 and b > 120:
                blue += 1
    return blue / max(n, 1) >= 0.18


def ice_right(im):
    rgb = im.convert("RGB")
    w, h = rgb.size
    ice = 0
    n = 0
    for y in range(int(h * 0.12), int(h * 0.40), 4):
        for x in range(int(w * 0.90), w, 4):
            r, g, b = rgb.getpixel((x, y))
            n += 1
            if b > r + 20 and g > r + 10 and b > 140:
                ice += 1
    return ice / max(n, 1)


def right_strip(im):
    w, _h = im.size
    edge = parchment_right(im)
    if edge is None:
        return None, w, 1.0
    strip = w - 1 - edge
    return edge, strip, strip / float(w)


def crop_right(im, path):
    w, h = im.size
    crop = im.crop((int(w * 0.78), 0, w, h))
    crop.save(path)
    print(f"crop {path} {crop.size[0]}x{crop.size[1]}", flush=True)


def pick_boost_mode():
    _path, cards = shot(OUT, "cards.png", True)
    if not looks_like_cards(cards):
        raise SystemExit("controller cards were not on screen")
    nsmbu.press("Left", frames=12)
    nsmbu.wait_frames(36)
    shot(OUT, "cards-left.png", True)
    press_a()
    shot(OUT, "after-boost-pick.png", True)
    deadline = time.time() + 20
    while time.time() < deadline:
        _path, im = shot(OUT, "count-wait.png", True)
        if looks_like_count(im):
            break
        nsmbu.wait_frames(24)
    else:
        raise SystemExit("controller count did not open")
    press_a()
    shot(OUT, "after-count.png", True)
    deadline = time.time() + 20
    while time.time() < deadline:
        _path, im = shot(OUT, "ok-wait.png", True)
        if looks_like_ok(im):
            break
        nsmbu.wait_frames(24)
    else:
        raise SystemExit("Boost Mode confirm did not open")
    press_a()
    shot(OUT, "after-ok.png", True)
    return wait_map_after_cards(OUT, "after-boost", presses=16)


def leave_map_view():
    path, im = shot(OUT, "map-view-check.png", True)
    if not looks_like_map_view(im):
        return im
    nsmbu.touch(0.82, 0.90, frames=20)
    nsmbu.wait_frames(48)
    path, im = shot(OUT, "map-view-left.png", True)
    if looks_like_map_view(im):
        nsmbu.press("B", frames=12)
        nsmbu.wait_frames(48)
        path, im = shot(OUT, "map-view-left-b.png", True)
    if looks_like_map_view(im):
        nsmbu.press("L", frames=12)
        nsmbu.wait_frames(48)
        path, im = shot(OUT, "map-view-left-l.png", True)
    return im


def wait_pane(timeout=8):
    deadline = time.monotonic() + timeout
    n = 0
    last = None
    while time.monotonic() < deadline:
        n += 1
        path, im = shot(OUT, f"pane-{n:02d}.png", True)
        ice = ice_right(im)
        up = pane_up(im)
        print(
            f"pane {int(up)} ice={ice:.3f} mapview={int(looks_like_map_view(im))} "
            f"node={nsmbu.status().node_name}",
            flush=True,
        )
        last = (path, im)
        if up or ice >= 0.20:
            shot(OUT, f"pane-{n:02d}-tv.png", False)
            return path, im
        nsmbu.wait_frames(15)
    if last:
        shot(OUT, "pane-last-tv.png", False)
        return last
    raise SystemExit("GamePad course pane did not appear")


def pad_lines():
    path = session_log()
    if not os.path.isfile(path):
        return ""
    with open(path, encoding="utf-8", errors="replace") as fh:
        lines = [line.rstrip() for line in fh if "[pad]" in line]
    return "\n".join(lines[-20:])


os.makedirs(OUT, exist_ok=True)
write_boot_settings()
os.environ["NSMBU_DRC_MODE"] = "gamepad"
open_game()
reach_cards(OUT, title_shots=True, file_select_retry=True)
pick_boost_mode()
boot = wait_map()
print(
    f"boot map node={boot.node_name} lock={boot.map_lock} "
    f"x={boot.map_x} node_x={boot.node_x}",
    flush=True,
)
shot(OUT, "boot-map-drc.png", True)
shot(OUT, "boot-map-tv.png", False)
leave_map_view()
nsmbu.press("A", frames=16)
path, im = wait_pane()
shot(OUT, "boot-pane-tv.png", False)
if pane_up(im) or ice_right(im) >= 0.20:
    print("pane opened on the boot map node", flush=True)
else:
    nsmbu.goto("8-1")
    wait_course("8-1")
    shot(OUT, "course-drc.png", True)
    shot(OUT, "course-tv.png", False)
    nsmbu.leave()
    full = wait_map()
    print(
        f"map node={full.node_name} lock={full.map_lock} "
        f"x={full.map_x} node_x={full.node_x}",
        flush=True,
    )
    print(pad_lines(), flush=True)
    nsmbu.wait_frames(120)
    path, im = shot(OUT, "moat-map-drc.png", True)
    shot(OUT, "moat-map-tv.png", False)
    crop_right(im, os.path.join(OUT, "moat-map-drc-right.png"))
    im = leave_map_view()
    if pane_up(im) or ice_right(im) >= 0.20:
        print("pane already on the map", flush=True)
        path = os.path.join(OUT, "map-view-check.png")
    else:
        nsmbu.press("A", frames=16)
        path, im = wait_pane()
        shot(OUT, "pane-tv.png", False)
        if looks_like_map_view(im):
            leave_map_view()
            nsmbu.press("A", frames=20)
            path, im = wait_pane()
            shot(OUT, "pane-tv-2.png", False)
shot(OUT, "moat-tv.png", False)
crop_right(im, os.path.join(OUT, "moat-drc-right.png"))
dump = nsmbu.debug_dump()
print(f"dump {dump}", flush=True)
edge, strip, frac = right_strip(im)
ice = ice_right(im)
print(
    f"drc pane right={edge} strip={strip} frac={frac:.3f} ice={ice:.3f} size={im.size}",
    flush=True,
)
print(pad_lines(), flush=True)
if im.size[0] < 800 or im.size[1] < 400:
    raise SystemExit(f"GamePad scan too small {im.size}")
if ice >= 0.20:
    raise SystemExit(f"GamePad course pane leaves a right-side ice strip ({ice:.1%})")
if not pane_up(im):
    raise SystemExit("GamePad scan is not the course pane")
if frac >= 0.04:
    raise SystemExit(
        f"GamePad course pane leaves a right-side strip {strip}px ({frac:.1%}) at x={edge}"
    )
print("GamePad course pane covers the right side", flush=True)
print(f"shots {path}", flush=True)