"""Shared GamePad boot helpers for the live repro scripts."""

import os
import time

from PIL import Image

import nsmbu
import tmpdir

GAMEPAD_BOOT_KEYS = {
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


def write_boot_settings(**extra):
    keys = dict(GAMEPAD_BOOT_KEYS)
    keys.update(extra)
    nsmbu.boot_settings(**keys)


def session_log():
    return os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "logs", "nsmbu.log")


def shot(out, name, drc=True, ahead=1):
    path = os.path.join(out, name)
    kwargs = {"drc": drc}
    if ahead is not None:
        kwargs["ahead"] = ahead
    nsmbu.screenshot(path, **kwargs)
    im = Image.open(path)
    im.load()
    print(f"shot {path} {im.size[0]}x{im.size[1]} drc={int(drc)}", flush=True)
    return path, im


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
    nsmbu.wait_frames(72)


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
    # Map View Hide Posts is also a blue button on the lower right.
    # The wide map HUD keeps Menu, or Map View on the left with Items.
    menu = blue_frac(im, 0.72, 0.04, 0.98, 0.16)
    map_view = blue_frac(im, 0.02, 0.86, 0.32, 0.98)
    items = blue_frac(im, 0.68, 0.86, 0.98, 0.98)
    return menu >= 0.12 or (map_view >= 0.12 and items >= 0.12)


def parchment_pixel(rgb):
    r, g, b = rgb[:3]
    return r > 190 and g > 185 and b > 170 and abs(r - g) < 35


def dark_pane_pixel(rgb):
    r, g, b = rgb[:3]
    return r < 90 and g < 40 and b < 20 and r > g and g >= b


def orange_banner_pixel(rgb):
    r, g, b = rgb[:3]
    return r > 140 and g < 80 and b < 40 and r > g + 60


def frac(im, pred, x0, y0, x1, y1, step=5):
    rgb = im.convert("RGB")
    w, h = rgb.size
    hit = 0
    n = 0
    for y in range(int(h * y0), int(h * y1), step):
        for x in range(int(w * x0), int(w * x1), step):
            n += 1
            if pred(rgb.getpixel((x, y))):
                hit += 1
    return hit / max(n, 1)


def pane_up(im):
    # World 1 panes are pale parchment. Castle panes such as Meteor Moat
    # are a dark brown card with an orange title banner and no map HUD.
    if frac(im, parchment_pixel, 0.22, 0.28, 0.70, 0.50) >= 0.30:
        return True
    if hud_up(im):
        return False
    dark = frac(im, dark_pane_pixel, 0.20, 0.30, 0.80, 0.70)
    banner = frac(im, orange_banner_pixel, 0.10, 0.16, 0.90, 0.30)
    return dark >= 0.45 and banner >= 0.25


def wait_hud(out, name, timeout=20, drc=True):
    deadline = time.monotonic() + timeout
    last = None
    n = 0
    while time.monotonic() < deadline:
        n += 1
        path, im = shot(out, f"{name}-{n:02d}.png", drc)
        last = (path, im)
        if hud_up(im):
            return path, im
        nsmbu.wait_frames(18)
    if last:
        return last
    screen = "GamePad" if drc else "TV"
    raise SystemExit(f"{name} {screen} HUD did not appear")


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


def looks_like_tv_prompt(im):
    rgb = im.convert("RGB")
    w, h = rgb.size
    yellow = 0
    n = 0
    for y in range(int(h * 0.72), int(h * 0.90), 4):
        for x in range(int(w * 0.12), int(w * 0.88), 6):
            r, g, b = rgb.getpixel((x, y))
            n += 1
            if r > 180 and g > 150 and b < 80:
                yellow += 1
    return yellow / max(n, 1) >= 0.04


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


def reach_cards(out, title_shots=False, file_select_retry=False):
    deadline = time.time() + 100
    last_press = 0.0
    saw_files = False
    n = 0
    titled = False
    while time.time() < deadline:
        st = nsmbu.status()
        nsmbu.pulse(st)
        print(f"boot scene={st.scene or '-'} pack={st.pack}", flush=True)
        n += 1
        _path, im = shot(out, f"boot-{n:02d}.png", True)
        if title_shots and not titled and st.scene == "Title":
            shot(out, "title-drc.png", True)
            shot(out, "title-tv.png", False)
            titled = True
        if looks_like_cards(im):
            shot(out, "cards.png", True)
            return
        if file_select_retry and looks_like_file_select(im):
            saw_files = True
        if time.time() - last_press > 1.5:
            press_a()
            last_press = time.time()
            if file_select_retry and saw_files:
                nsmbu.wait_frames(48)
                _path, im = shot(out, "cards.png", True)
                if looks_like_cards(im):
                    return
        nsmbu.wait_frames(18)
    raise SystemExit("controller cards did not open")


def wait_ok(out, label):
    deadline = time.time() + 20
    while time.time() < deadline:
        _path, im = shot(out, f"{label}-ok-wait.png", True)
        if looks_like_ok(im):
            return
        nsmbu.wait_frames(24)
    raise SystemExit(f"{label} confirm did not open")


def wait_map_after_cards(out, prefix, presses=20):
    for i in range(presses):
        press_a()
        shot(out, f"{prefix}-a-{i + 1:02d}.png", True)
        st = nsmbu.status()
        if st.node_name:
            return st
    raise SystemExit("world map did not open after the controller cards")


def pick_one_player(out):
    _path, cards = shot(out, "cards.png", True)
    if not looks_like_cards(cards):
        raise SystemExit("controller cards were not on screen")
    nsmbu.press("Right", frames=12)
    nsmbu.wait_frames(30)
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
    nsmbu.wait_frames(36)
    shot(out, "cards-left.png", True)
    press_a()
    shot(out, "after-boost-pick.png", True)
    deadline = time.time() + 20
    while time.time() < deadline:
        _path, im = shot(out, "count-wait.png", True)
        if looks_like_count(im):
            break
        nsmbu.wait_frames(24)
    else:
        raise SystemExit("controller count did not open")
    press_a()
    shot(out, "after-count.png", True)
    wait_ok(out, "boost")
    press_a()
    shot(out, "after-ok.png", True)
    return wait_map_after_cards(out, "boost")


def wait_map(timeout=90):
    st = nsmbu.wait_map(timeout=timeout)
    deadline = time.monotonic() + min(30.0, float(timeout))
    while st.map_lock:
        if time.monotonic() >= deadline:
            raise SystemExit(f"timeout waiting for map unlock: {st}")
        nsmbu.pulse(st)
        nsmbu.wait_frames(15)
        st = nsmbu.status()
    nsmbu.wait_frames(72)
    return st


def wait_course(pack="8-1", timeout=90):
    return nsmbu.wait_course(pack=pack, timeout=timeout)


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


def boot_gamepad(out, mode, title_shots=False, file_select_retry=False):
    os.makedirs(out, exist_ok=True)
    write_boot_settings()
    open_game()
    reach_cards(out, title_shots=title_shots, file_select_retry=file_select_retry)
    if mode == "one":
        return pick_one_player(out)
    if mode == "boost":
        return pick_boost_mode(out)
    raise SystemExit(f"unknown controller mode {mode}")


def leave_to_moat(out):
    deadline = time.monotonic() + 20
    while True:
        try:
            nsmbu.goto("8-1")
            break
        except nsmbu.GameError as exc:
            if "scene busy" not in str(exc) or time.monotonic() >= deadline:
                raise
            nsmbu.wait_frames(15)
    wait_course("8-1")
    shot(out, "course-drc.png", True)
    nsmbu.leave()
    st = wait_map()
    print(
        f"moat node={st.node_name} lock={st.map_lock} "
        f"x={st.map_x} node_x={st.node_x}",
        flush=True,
    )
    return st