"""Shared GamePad boot helpers for the live repro scripts."""

import os
import sys
import time

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPTS = os.path.dirname(HERE)
CLI_DIR = os.path.join(os.path.dirname(SCRIPTS), "cli")
if CLI_DIR not in sys.path:
    sys.path.insert(0, CLI_DIR)

import nsmbu

sys.path.insert(0, os.path.join(nsmbu.ROOT, "tools", "lib"))
import tmpdir


def session_log():
    return os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "logs", "nsmbu.log")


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


def shot(out, name, drc=True):
    path = os.path.join(out, name)
    last = None
    for attempt in range(4):
        if os.path.isfile(path):
            os.remove(path)
        try:
            nsmbu.exchange({"cmd": "screenshot", "path": path, "drc": drc, "ahead": 1})
            im = open_png(path)
            print(f"shot {path} {im.size[0]}x{im.size[1]} drc={int(drc)}", flush=True)
            return path, im
        except Exception as exc:
            last = exc
            print(f"shot retry {name} {attempt + 1}: {exc}", flush=True)
            time.sleep(0.6)
    raise SystemExit(f"screenshot failed {name}: {last}")


def open_game():
    os.environ["NSMBU_DRC_MODE"] = "gamepad"
    os.environ["SDL_VIDEODRIVER"] = "x11"
    deadline = time.monotonic() + 20
    last = None
    while time.monotonic() < deadline:
        try:
            nsmbu.open()
            return
        except OSError as exc:
            last = exc
            if getattr(exc, "errno", None) != 26:
                raise
            time.sleep(0.5)
    raise SystemExit(f"game binary stayed busy: {last}")


def press_a():
    nsmbu.press("A", frames=14)
    time.sleep(1.2)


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


def blue_frac(im, x0, y0, x1, y1):
    rgb = im.convert("RGB")
    w, h = rgb.size
    blue = 0
    n = 0
    for y in range(int(h * y0), int(h * y1), 3):
        for x in range(int(w * x0), int(w * x1), 3):
            r, g, b = rgb.getpixel((x, y))
            n += 1
            if b > r + 40 and b > g + 20 and b > 120:
                blue += 1
    return blue / max(n, 1)


def hud_up(im):
    menu = blue_frac(im, 0.72, 0.04, 0.98, 0.16)
    map_view = blue_frac(im, 0.02, 0.86, 0.32, 0.98)
    items = blue_frac(im, 0.68, 0.86, 0.98, 0.98)
    return menu >= 0.12 or map_view >= 0.12 or items >= 0.12


def parchment_pixel(rgb):
    r, g, b = rgb[:3]
    return r > 190 and g > 185 and b > 170 and abs(r - g) < 35


def pane_up(im):
    rgb = im.convert("RGB")
    w, h = rgb.size
    pale = 0
    n = 0
    for y in range(int(h * 0.28), int(h * 0.50), 5):
        for x in range(int(w * 0.22), int(w * 0.70), 5):
            n += 1
            if parchment_pixel(rgb.getpixel((x, y))):
                pale += 1
    return pale / max(n, 1) >= 0.30


def looks_like_map_view(im):
    # The map HUD Items button is also blue. Map View zoom hides Menu.
    if blue_frac(im, 0.72, 0.04, 0.98, 0.16) >= 0.12:
        return False
    return blue_frac(im, 0.62, 0.86, 0.96, 0.96) >= 0.18


def looks_like_items(im):
    rgb = im.convert("RGB")
    w, h = rgb.size
    tray = 0
    n = 0
    for y in range(int(h * 0.62), int(h * 0.82), 4):
        for x in range(int(w * 0.12), int(w * 0.88), 6):
            r, g, b = rgb.getpixel((x, y))
            n += 1
            if b > r + 30 and b > g + 10 and b > 140:
                tray += 1
    title = 0
    tn = 0
    for y in range(int(h * 0.04), int(h * 0.14), 3):
        for x in range(int(w * 0.04), int(w * 0.22), 3):
            r, g, b = rgb.getpixel((x, y))
            tn += 1
            if r > 200 and g > 200 and b > 200:
                title += 1
    return tray / max(n, 1) >= 0.18 and title / max(tn, 1) >= 0.08


def looks_like_course(im):
    rgb = im.convert("RGB")
    w, h = rgb.size
    lava = 0
    n = 0
    for y in range(int(h * 0.86), int(h * 0.98), 3):
        for x in range(int(w * 0.10), int(w * 0.90), 6):
            r, g, b = rgb.getpixel((x, y))
            n += 1
            if r > 160 and g < 90 and b < 70:
                lava += 1
    return lava / max(n, 1) >= 0.20


def reach_cards(out):
    deadline = time.time() + 100
    last_press = 0.0
    n = 0
    while time.time() < deadline:
        st = raw_status()
        nsmbu.pulse(st)
        print(f"boot scene={st.get('scene') or '-'} pack={st.get('pack')}", flush=True)
        n += 1
        _path, im = shot(out, f"boot-{n:02d}.png", True)
        if looks_like_cards(im):
            shot(out, "cards.png", True)
            return
        if time.time() - last_press > 1.5:
            press_a()
            last_press = time.time()
        time.sleep(0.3)
    raise SystemExit("controller cards did not open")


def wait_ok(out, label):
    deadline = time.time() + 20
    while time.time() < deadline:
        _path, im = shot(out, f"{label}-ok-wait.png", True)
        if looks_like_ok(im):
            return
        time.sleep(0.4)
    raise SystemExit(f"{label} confirm did not open")


def wait_map_after_cards(out, prefix):
    for i in range(20):
        press_a()
        shot(out, f"{prefix}-a-{i + 1:02d}.png", True)
        st = raw_status()
        if st.get("node_name"):
            return st
    raise SystemExit("world map did not open after the controller cards")


def pick_one_player(out):
    _path, cards = shot(out, "cards.png", True)
    if not looks_like_cards(cards):
        raise SystemExit("controller cards were not on screen")
    nsmbu.press("Right", frames=12)
    time.sleep(0.5)
    shot(out, "cards-right.png", True)
    press_a()
    shot(out, "after-one-pick.png", True)
    wait_ok(out, "one")
    press_a()
    shot(out, "after-ok.png", True)
    return wait_map_after_cards(out, "one")


def pick_boost_mode(out):
    _path, cards = shot(out, "cards.png", True)
    if not looks_like_cards(cards):
        raise SystemExit("controller cards were not on screen")
    nsmbu.press("Left", frames=12)
    time.sleep(0.6)
    shot(out, "cards-left.png", True)
    press_a()
    shot(out, "after-boost-pick.png", True)
    deadline = time.time() + 20
    while time.time() < deadline:
        _path, im = shot(out, "count-wait.png", True)
        if looks_like_count(im):
            break
        time.sleep(0.4)
    else:
        raise SystemExit("controller count did not open")
    press_a()
    shot(out, "after-count.png", True)
    wait_ok(out, "boost")
    press_a()
    shot(out, "after-ok.png", True)
    return wait_map_after_cards(out, "boost")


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
            time.sleep(1.2)
            return st
        if now >= deadline:
            raise SystemExit(f"timeout waiting for map: {st}")
        time.sleep(0.25)


def wait_course(pack="8-1", timeout=90):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        st = raw_status()
        nsmbu.pulse(st)
        player = st.get("player") or {}
        x = float(player.get("x") or 0)
        y = float(player.get("y") or 0)
        if (
            st.get("pack") == pack
            and st.get("course")
            and st.get("area")
            and abs(x) > 50
            and y < -200
        ):
            time.sleep(1.0)
            return st
        time.sleep(0.25)
    raise SystemExit(f"timeout waiting for {pack}: {raw_status()}")


def pad_lines(limit=40):
    path = session_log()
    if not os.path.isfile(path):
        return []
    with open(path, encoding="utf-8", errors="replace") as fh:
        lines = [line.rstrip() for line in fh if "[pad]" in line]
    return lines[-limit:]


def last_role():
    role = ""
    for line in pad_lines(200):
        if "[pad] role " in line:
            role = line
    return role


def boot_gamepad(out, mode):
    os.makedirs(out, exist_ok=True)
    write_settings()
    open_game()
    reach_cards(out)
    if mode == "one":
        return pick_one_player(out)
    if mode == "boost":
        return pick_boost_mode(out)
    raise SystemExit(f"unknown controller mode {mode}")


def leave_to_moat(out):
    nsmbu.goto("8-1")
    wait_course("8-1")
    shot(out, "course-drc.png", True)
    nsmbu.leave()
    st = wait_map()
    print(
        f"moat node={st.get('node_name')} lock={st.get('map_lock')} "
        f"x={st.get('map_x')} node_x={st.get('node_x')}",
        flush=True,
    )
    return st
