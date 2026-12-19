"""Reproduce the GamePad course pane on Meteor Moat.

    nsmbu-agent py -s gppane probes/gamepad/gamepad_pane_repro.py

Boots GamePad only at 1440p, picks 1 Player, opens 8-1, and leaves to
Meteor Moat. One A on that node should show the GamePad course pane.
The probe writes the GamePad scan and the TV scan after that A.
"""

import os
import sys
import time

from PIL import Image

import nsmbu

sys.path.insert(0, os.path.join(nsmbu.ROOT, "tools", "lib"))
import tmpdir

OUT = tmpdir.path("gamepad-pane")


def write_settings():
    user = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name())
    os.makedirs(user, exist_ok=True)
    src = os.path.join(nsmbu.ROOT, "nsmbu", "settings.ini")
    dst = os.path.join(user, "settings.ini")
    lines = []
    if os.path.isfile(src):
        with open(src, encoding="utf-8") as fh:
            lines = fh.readlines()
    keys = {
        "drcMode": "gamepad",
        "resScale": "2",
        "audioMute": "1",
        "fxaa": "1",
        "noclip": "0",
        "superStar": "0",
        "aspect": "16:9",
        "aspectStretch": "0",
        "windowWidth": "1880",
        "windowHeight": "1080",
    }
    seen = set()
    out = []
    for line in lines:
        key = line.split("=", 1)[0]
        if key in keys:
            out.append(f"{key}={keys[key]}\n")
            seen.add(key)
        else:
            out.append(line)
    for key, value in keys.items():
        if key not in seen:
            out.append(f"{key}={value}\n")
    with open(dst, "w", encoding="utf-8") as fh:
        fh.writelines(out)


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
    last = None
    for attempt in range(4):
        if os.path.isfile(path):
            os.remove(path)
        try:
            nsmbu.exchange({"cmd": "screenshot", "path": path, "drc": drc})
            im = open_png(path)
            print(f"shot {path} {im.size[0]}x{im.size[1]} drc={int(drc)}", flush=True)
            return path, im
        except Exception as exc:
            last = exc
            print(f"shot retry {name} {attempt+1}: {exc}", flush=True)
            time.sleep(0.6)
    raise SystemExit(f"screenshot failed {name}: {last}")


def parchment_pixel(rgb):
    r, g, b = rgb[:3]
    return r > 190 and g > 190 and b > 180 and abs(r - g) < 25 and abs(g - b) < 30


def pane_up(im):
    rgb = im.convert("RGB")
    w, h = rgb.size
    samples = []
    for y in range(int(h * 0.42), int(h * 0.58), 8):
        for x in range(int(w * 0.28), int(w * 0.55), 8):
            samples.append(rgb.getpixel((x, y)))
    if not samples:
        return False
    bright = sum(1 for p in samples if parchment_pixel(p))
    return bright / len(samples) >= 0.45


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


def hud_offtv(im):
    rgb = im.convert("RGB")
    w, h = rgb.size
    blue = 0
    n = 0
    for y in range(int(h * 0.88), int(h * 0.97), 3):
        for x in range(int(w * 0.04), int(w * 0.28), 4):
            r, g, b = rgb.getpixel((x, y))
            n += 1
            if b > r + 40 and b > g + 20 and b > 120:
                blue += 1
    return blue / max(n, 1) >= 0.12


def press_a():
    nsmbu.press("A", frames=12)
    time.sleep(1.2)


def reach_map():
    deadline = time.time() + 120
    last_press = 0.0
    while time.time() < deadline:
        st = raw_status()
        nsmbu.pulse(st)
        print(f"boot scene={st.get('scene') or '-'} node={st.get('node_name')}", flush=True)
        if st.get("map") and st.get("node_name") and not st.get("map_lock"):
            time.sleep(1.5)
            return st
        if time.time() - last_press > 1.5:
            press_a()
            last_press = time.time()
        time.sleep(0.3)
    raise SystemExit("world map did not open")


def wait_map(timeout=90):
    deadline = time.monotonic() + timeout
    last_print = 0.0
    while True:
        st = raw_status()
        nsmbu.pulse(st)
        now = time.monotonic()
        if now - last_print >= 2.0:
            print(
                f"map node={st.get('node_name')} map={st.get('map')} lock={st.get('map_lock')}",
                flush=True,
            )
            last_print = now
        if st.get("map") and st.get("node_name") and not st.get("map_lock"):
            time.sleep(1.5)
            return st
        if now >= deadline:
            raise SystemExit(f"timeout waiting for map: {st}")
        time.sleep(0.25)


def wait_course(timeout=90):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        st = raw_status()
        nsmbu.pulse(st)
        if st.get("pack") == "8-1" and st.get("course") and st.get("area"):
            time.sleep(1.0)
            return st
        time.sleep(0.25)
    raise SystemExit(f"timeout waiting for 8-1: {raw_status()}")


def capture_after_a(prefix):
    nsmbu.press("A", frames=8)
    found = None
    for i in range(16):
        path, im = shot(f"{prefix}-{i+1:02d}.png", True)
        pane = pane_up(im)
        ice = ice_right(im)
        print(
            f"{prefix} {i+1:02d} pane={int(pane)} ice={ice:.3f} offtv={int(hud_offtv(im))} "
            f"node={raw_status().get('node_name')} pack={raw_status().get('pack')}",
            flush=True,
        )
        if pane or ice >= 0.15:
            shot(f"{prefix}-tv.png", False)
            found = (path, im)
            break
        time.sleep(0.15)
    if found is None:
        shot(f"{prefix}-tv.png", False)
    return found

os.makedirs(OUT, exist_ok=True)
write_settings()
os.environ["NSMBU_DRC_MODE"] = "gamepad"
nsmbu.open()
reach_map()
shot("map-drc.png", True)
shot("map-tv.png", False)
nsmbu.goto("8-1")
wait_course()
shot("course-drc.png", True)
nsmbu.leave()
full = wait_map()
print(
    f"moat node={full.get('node_name')} lock={full.get('map_lock')} "
    f"x={full.get('map_x')} node_x={full.get('node_x')}",
    flush=True,
)
path, im = shot("moat-drc.png", True)
shot("moat-tv.png", False)
if hud_offtv(im):
    print("Off-TV HUD on the GamePad map; Minus should leave it", flush=True)
    nsmbu.press("Minus", frames=12)
    time.sleep(1.0)
    path, im = shot("moat-minus-drc.png", True)
    shot("moat-minus-tv.png", False)
found = capture_after_a("pane")
if found is None:
    print("first A did not show the pane; Minus then A", flush=True)
    nsmbu.press("B", frames=10)
    time.sleep(0.6)
    nsmbu.press("Minus", frames=12)
    time.sleep(1.0)
    shot("after-b-minus-drc.png", True)
    found = capture_after_a("pane2")
if found is None:
    raise SystemExit("GamePad course pane did not appear")
path, im = found
print(f"pane shot {path} ice={ice_right(im):.3f} size={im.size}", flush=True)
