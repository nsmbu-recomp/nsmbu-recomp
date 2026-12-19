"""Boot GamePad Boost Mode and leave the world map open.

    nsmbu-agent py -s gppane probes/gamepad/gamepad_pane_hold.py

The next script can open the GamePad course pane on that map.
"""

import os
import sys
import time

from PIL import Image

import nsmbu

sys.path.insert(0, os.path.join(nsmbu.ROOT, "tools", "lib"))
import tmpdir

OUT = tmpdir.path("gamepad-pane-hold")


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
    if os.path.isfile(path):
        os.remove(path)
    nsmbu.exchange({"cmd": "screenshot", "path": path, "drc": drc})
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


def looks_like_count(im):
    if looks_like_file_select(im) or grass_bottom(im) or not sky_top(im):
        return False
    rgb = im.convert("RGB")
    w, h = rgb.size
    white = 0
    n = 0
    for y in range(int(h * 0.38), int(h * 0.62), 8):
        for x in range(int(w * 0.08), int(w * 0.92), 8):
            r, g, b = rgb.getpixel((x, y))
            n += 1
            if r > 200 and g > 200 and b > 200:
                white += 1
    return white / max(n, 1) >= 0.28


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


def press_a():
    nsmbu.press("A", frames=14)
    time.sleep(1.4)


def reach_cards():
    deadline = time.time() + 100
    last_press = 0.0
    n = 0
    while time.time() < deadline:
        st = raw_status()
        nsmbu.pulse(st)
        print(f"boot scene={st.get('scene') or '-'} pack={st.get('pack')}", flush=True)
        n += 1
        _path, im = shot(f"boot-{n:02d}.png", True)
        if looks_like_cards(im):
            shot("cards.png", True)
            return
        if time.time() - last_press > 1.5:
            press_a()
            last_press = time.time()
        time.sleep(0.3)
    raise SystemExit("controller cards did not open")


def pick_boost_mode():
    _path, cards = shot("cards.png", True)
    if not looks_like_cards(cards):
        raise SystemExit("controller cards were not on screen")
    nsmbu.press("Left", frames=12)
    time.sleep(0.6)
    press_a()
    deadline = time.time() + 20
    while time.time() < deadline:
        _path, im = shot("count-wait.png", True)
        if looks_like_count(im):
            break
        time.sleep(0.4)
    else:
        raise SystemExit("controller count did not open")
    press_a()
    deadline = time.time() + 20
    while time.time() < deadline:
        _path, im = shot("ok-wait.png", True)
        if looks_like_ok(im):
            break
        time.sleep(0.4)
    else:
        raise SystemExit("Boost Mode confirm did not open")
    press_a()
    for _i in range(16):
        press_a()
        st = raw_status()
        if st.get("node_name"):
            return st
    raise SystemExit("world map did not open after 1-5 Players")


def wait_map(timeout=90):
    deadline = time.monotonic() + timeout
    while True:
        st = raw_status()
        nsmbu.pulse(st)
        if st.get("map") and st.get("node_name") and not st.get("map_lock"):
            time.sleep(1.5)
            return st
        if time.monotonic() >= deadline:
            raise SystemExit(f"timeout waiting for map: {st}")
        time.sleep(0.25)

os.makedirs(OUT, exist_ok=True)
write_settings()
os.environ["NSMBU_DRC_MODE"] = "gamepad"
nsmbu.open()
reach_cards()
pick_boost_mode()
st = wait_map()
shot("map-drc.png", True)
shot("map-tv.png", False)
print(f"hold map node={st.get('node_name')} scene={st.get('scene')}", flush=True)
