"""1 Player GamePad course pane on Meteor Moat.

    nsmbu-agent py -s gp1p probes/gamepad/gamepad_pane_one.py

Boots GamePad only at 1440p, picks 1 Player, opens 8-1, leaves to
Meteor Moat, and presses A. The GamePad course pane must cover the
right side. The check fails when title-screen ice stays in a right
strip, or when the pane stops short of the right edge.
"""

import os
import sys
import time

from PIL import Image

import nsmbu

sys.path.insert(0, os.path.join(nsmbu.ROOT, "tools", "lib"))
import tmpdir

OUT = tmpdir.path("gamepad-pane-one")
LOG = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "logs", "nsmbu.log")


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


def grass_bottom(im):
    rgb = im.convert("RGB")
    w, h = rgb.size
    green = 0
    n = 0
    for y in range(int(h * 0.88), int(h * 0.96), 4):
        for x in range(int(w * 0.20), int(w * 0.80), 8):
            r, g, b = rgb.getpixel((x, y))
            n += 1
            if g > r + 20 and g > b + 20 and g > 80:
                green += 1
    return green / max(n, 1) >= 0.25


def sky_top(im):
    rgb = im.convert("RGB")
    w, h = rgb.size
    blue = 0
    n = 0
    for y in range(int(h * 0.04), int(h * 0.16), 4):
        for x in range(int(w * 0.30), int(w * 0.70), 8):
            r, g, b = rgb.getpixel((x, y))
            n += 1
            if b > r + 30 and b > g + 10 and b > 140:
                blue += 1
    return blue / max(n, 1) >= 0.45


def looks_like_file_select(im):
    rgb = im.convert("RGB")
    w, h = rgb.size
    yellow = 0
    n = 0
    for y in range(int(h * 0.08), int(h * 0.20), 4):
        for x in range(int(w * 0.38), int(w * 0.62), 4):
            r, g, b = rgb.getpixel((x, y))
            n += 1
            if r > 180 and g > 140 and b < 80:
                yellow += 1
    return yellow / max(n, 1) >= 0.08


def looks_like_cards(im):
    if grass_bottom(im) or looks_like_file_select(im) or not sky_top(im):
        return False
    rgb = im.convert("RGB")
    w, h = rgb.size
    white = 0
    n = 0
    for y in range(int(h * 0.38), int(h * 0.62), 8):
        for x in list(range(int(w * 0.12), int(w * 0.38), 8)) + list(
            range(int(w * 0.62), int(w * 0.88), 8)
        ):
            r, g, b = rgb.getpixel((x, y))
            n += 1
            if r > 200 and g > 200 and b > 200:
                white += 1
    return white / max(n, 1) >= 0.35


def looks_like_ok(im):
    if looks_like_file_select(im) or grass_bottom(im) or not sky_top(im):
        return False
    rgb = im.convert("RGB")
    w, h = rgb.size
    white = 0
    n = 0
    for y in range(int(h * 0.55), int(h * 0.78), 8):
        for x in range(int(w * 0.28), int(w * 0.72), 8):
            r, g, b = rgb.getpixel((x, y))
            n += 1
            if r > 200 and g > 200 and b > 200:
                white += 1
    return white / max(n, 1) >= 0.28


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


def press_a():
    nsmbu.press("A", frames=14)
    time.sleep(1.2)


def reach_cards():
    deadline = time.time() + 100
    last_press = 0.0
    n = 0
    titled = False
    while time.time() < deadline:
        st = raw_status()
        nsmbu.pulse(st)
        print(f"boot scene={st.get('scene') or '-'} pack={st.get('pack')}", flush=True)
        n += 1
        _path, im = shot(f"boot-{n:02d}.png", True)
        if not titled and st.get("scene") == "Title":
            shot("title-drc.png", True)
            titled = True
        if looks_like_cards(im):
            shot("cards.png", True)
            return
        if time.time() - last_press > 1.5:
            press_a()
            last_press = time.time()
        time.sleep(0.3)
    raise SystemExit("controller cards did not open")


def pick_one_player():
    _path, cards = shot("cards.png", True)
    if not looks_like_cards(cards):
        raise SystemExit("controller cards were not on screen")
    nsmbu.press("Right", frames=12)
    time.sleep(0.5)
    shot("cards-right.png", True)
    press_a()
    shot("after-one-pick.png", True)
    deadline = time.time() + 20
    while time.time() < deadline:
        _path, im = shot("ok-wait.png", True)
        if looks_like_ok(im):
            break
        time.sleep(0.4)
    else:
        raise SystemExit("1 Player confirm did not open")
    press_a()
    shot("after-ok.png", True)
    for i in range(20):
        press_a()
        shot(f"after-one-a-{i+1:02d}.png", True)
        st = raw_status()
        if st.get("node_name"):
            return st
    raise SystemExit("world map did not open after 1 Player")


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


def report(tag, im):
    ice = ice_right(im)
    pale = parchment(im)
    dark = dark_curtain(im)
    edge, gap, frac = pane_right_gap(im)
    st = raw_status()
    print(
        f"{tag} ice={ice:.3f} pale={pale:.3f} dark={dark:.3f} "
        f"edge={edge} gap={gap} frac={frac:.3f} node={st.get('node_name')} "
        f"scene={st.get('scene')} course={st.get('course')}",
        flush=True,
    )
    w, h = im.size
    im.crop((int(w * 0.82), 0, w, h)).save(os.path.join(OUT, f"{tag}-right.png"))
    return ice, pale, dark, frac


def catch_pane(tag="pane"):
    nsmbu.press("A", frames=8)
    hit = None
    for i in range(20):
        time.sleep(0.10)
        _p, im = shot(f"{tag}-{i:02d}.png", True)
        ice, pale, dark, frac = report(f"{tag}-{i:02d}", im)
        if pale >= 0.30 or ice >= 0.15 or (dark >= 0.35 and pale < 0.10):
            # dark curtain with a hole is the iris, not the course pane
            if dark >= 0.70 and pale < 0.10 and ice < 0.15:
                continue
            hit = (i, im, ice, pale, dark, frac)
            shot(f"{tag}-{i:02d}-tv.png", False)
            break
    return hit

os.makedirs(OUT, exist_ok=True)
write_settings()
os.environ["NSMBU_DRC_MODE"] = "gamepad"
os.environ["SDL_VIDEODRIVER"] = "x11"
nsmbu.open()
reach_cards()
pick_one_player()
boot = wait_map()
print(f"boot map node={boot.get('node_name')}", flush=True)
shot("boot-map-drc.png", True)
nsmbu.goto("8-1")
wait_course()
shot("course-drc.png", True)
nsmbu.leave()
st = wait_map()
print(f"moat node={st.get('node_name')} lock={st.get('map_lock')}", flush=True)
_p, im = shot("moat-drc.png", True)
shot("moat-tv.png", False)
report("moat", im)
print("press Minus", flush=True)
nsmbu.press("Minus", frames=16)
time.sleep(1.0)
_p, im = shot("minus-drc.png", True)
report("minus", im)
print("press Minus again", flush=True)
nsmbu.press("Minus", frames=16)
time.sleep(1.0)
_p, im = shot("minus-2-drc.png", True)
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
