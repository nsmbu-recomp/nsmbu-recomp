"""Open the GamePad course pane on Meteor Moat and dump the right edge.

    nsmbu-agent py -s gppane probes/gamepad/gamepad_pane_open.py

Boots GamePad only at 1440p, picks 1-5 Players, opens 8-1, and leaves to
Meteor Moat. Then it leaves Map View and touches the course node so the
GamePad course pane can appear. The probe writes the GamePad scan, the TV
scan, and the presented window.
"""

import os
import subprocess
import sys
import time

from PIL import Image

import nsmbu

sys.path.insert(0, os.path.join(nsmbu.ROOT, "tools", "lib"))
import tmpdir

OUT = tmpdir.path("gamepad-pane-open")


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


def crop_right(im, name):
    w, h = im.size
    path = os.path.join(OUT, name)
    im.crop((int(w * 0.78), 0, w, h)).save(path)
    print(f"crop {path}", flush=True)
    return path


def capture_window(name):
    path = os.path.join(OUT, name)
    env = os.environ.copy()
    env.setdefault("DISPLAY", ":1")
    try:
        subprocess.run(
            ["import", "-window", "root", path],
            check=True,
            env=env,
            timeout=8,
        )
        im = open_png(path)
        print(f"window {path} {im.size[0]}x{im.size[1]}", flush=True)
        return path, im
    except Exception as exc:
        print(f"window capture failed: {exc}", flush=True)
        return None, None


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
    shot("cards-left.png", True)
    press_a()
    shot("after-boost-pick.png", True)
    deadline = time.time() + 20
    while time.time() < deadline:
        _path, im = shot("count-wait.png", True)
        if looks_like_count(im):
            break
        time.sleep(0.4)
    else:
        raise SystemExit("controller count did not open")
    press_a()
    shot("after-count.png", True)
    deadline = time.time() + 20
    while time.time() < deadline:
        _path, im = shot("ok-wait.png", True)
        if looks_like_ok(im):
            break
        time.sleep(0.4)
    else:
        raise SystemExit("Boost Mode confirm did not open")
    press_a()
    shot("after-ok.png", True)
    for i in range(16):
        press_a()
        shot(f"after-boost-a-{i+1:02d}.png", True)
        st = raw_status()
        if st.get("node_name"):
            return st
    raise SystemExit("world map did not open after 1-5 Players")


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


def dump(tag):
    path, im = shot(f"{tag}-drc.png", True)
    shot(f"{tag}-tv.png", False)
    crop_right(im, f"{tag}-drc-right.png")
    capture_window(f"{tag}-window.png")
    print(
        f"{tag} pane={int(pane_up(im))} ice={ice_right(im):.3f} "
        f"mapview={int(looks_like_map_view(im))} node={raw_status().get('node_name')}",
        flush=True,
    )
    return path, im


def try_open_pane():
    path, im = dump("moat")
    if pane_up(im):
        return path, im
    if looks_like_map_view(im):
        print("Map View is up; press B", flush=True)
        nsmbu.press("B", frames=16)
        time.sleep(1.0)
        path, im = dump("after-b")
    if looks_like_map_view(im):
        print("Map View stayed; press L", flush=True)
        nsmbu.press("L", frames=16)
        time.sleep(1.0)
        path, im = dump("after-l")
    print("touch the course node", flush=True)
    nsmbu.touch(0.50, 0.48, frames=20)
    time.sleep(1.2)
    path, im = dump("after-touch")
    if pane_up(im) or ice_right(im) >= 0.15:
        return path, im
    print("touch missed; press A", flush=True)
    nsmbu.press("A", frames=16)
    time.sleep(1.2)
    path, im = dump("after-a")
    return path, im

os.makedirs(OUT, exist_ok=True)
write_settings()
os.environ["NSMBU_DRC_MODE"] = "gamepad"
nsmbu.open()
reach_cards()
pick_boost_mode()
wait_map()
dump("boot-map")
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
path, im = try_open_pane()
print(
    f"final pane={int(pane_up(im))} ice={ice_right(im):.3f} size={im.size} shot={path}",
    flush=True,
)
if not pane_up(im):
    raise SystemExit("GamePad course pane did not appear")
if ice_right(im) >= 0.15:
    raise SystemExit("GamePad course pane leaves a right-side ice strip")
print("GamePad course pane covers the right side", flush=True)
