"""GamePad course pane on Meteor Moat.

    python tools/scripting/gamepad_ui_overlay.py -s gpui

Boots GamePad only at 1440p, picks 1-5 Players so the GamePad is Boost
Mode, opens 8-1, and leaves to Meteor Moat. A on that node should show
the GamePad course pane across the picture. The check fails when that
pane is missing, or when a strip of another picture stays visible past
the pane on the right.
"""

import os
import sys
import time

from PIL import Image

import nsmbu

sys.path.insert(0, os.path.join(nsmbu.ROOT, "tools", "lib"))
import tmpdir

session = nsmbu.session("gpui")
OUT = tmpdir.path("gamepad-ui")
LOG = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", session.name, "logs", "nsmbu.log")


def write_settings():
    user = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", session.name)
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
    return session.exchange({"cmd": "status"})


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
            session.exchange({"cmd": "screenshot", "path": path, "drc": drc})
            im = open_png(path)
            print(f"shot {path} {im.size[0]}x{im.size[1]} drc={int(drc)}", flush=True)
            return path, im
        except Exception as exc:
            last = exc
            print(f"shot retry {name} {attempt+1}: {exc}", flush=True)
            time.sleep(0.6)
    raise SystemExit(f"screenshot failed {name}: {last}")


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


def open_game():
    deadline = time.monotonic() + 20
    last = None
    while time.monotonic() < deadline:
        try:
            session.open()
            return
        except OSError as exc:
            last = exc
            if getattr(exc, "errno", None) != 26:
                raise
            time.sleep(0.5)
    raise SystemExit(f"game binary stayed busy: {last}")


def press_a():
    session.press("A", frames=14)
    time.sleep(1.4)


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


def reach_cards():
    deadline = time.time() + 100
    last_press = 0.0
    saw_files = False
    n = 0
    titled = False
    while time.time() < deadline:
        st = raw_status()
        session.pulse(st)
        print(f"boot scene={st.get('scene') or '-'} pack={st.get('pack')}", flush=True)
        n += 1
        _path, im = shot(f"boot-{n:02d}.png", True)
        if not titled and st.get("scene") == "Title":
            shot("title-drc.png", True)
            shot("title-tv.png", False)
            titled = True
        if looks_like_cards(im):
            shot("cards.png", True)
            return
        if looks_like_file_select(im):
            saw_files = True
        if time.time() - last_press > 1.5:
            press_a()
            last_press = time.time()
            if saw_files:
                time.sleep(0.8)
                _path, im = shot("cards.png", True)
                if looks_like_cards(im):
                    return
        time.sleep(0.3)
    raise SystemExit("controller cards did not open")


def pick_boost_mode():
    _path, cards = shot("cards.png", True)
    if not looks_like_cards(cards):
        raise SystemExit("controller cards were not on screen")
    session.press("Left", frames=12)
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
        session.pulse(st)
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
        session.pulse(st)
        pack = st.get("pack")
        if pack == "8-1" and st.get("course") and st.get("area"):
            time.sleep(1.0)
            return st
        time.sleep(0.25)
    raise SystemExit(f"timeout waiting for 8-1: {raw_status()}")


def leave_map_view():
    path, im = shot("map-view-check.png", True)
    if not looks_like_map_view(im):
        return im
    # Hide Posts sits on the lower right of the GamePad Map View.
    session.touch(0.82, 0.90, frames=20)
    time.sleep(0.8)
    path, im = shot("map-view-left.png", True)
    if looks_like_map_view(im):
        session.press("B", frames=12)
        time.sleep(0.8)
        path, im = shot("map-view-left-b.png", True)
    if looks_like_map_view(im):
        session.press("L", frames=12)
        time.sleep(0.8)
        path, im = shot("map-view-left-l.png", True)
    return im


def wait_pane(timeout=8):
    deadline = time.monotonic() + timeout
    n = 0
    last = None
    while time.monotonic() < deadline:
        n += 1
        path, im = shot(f"pane-{n:02d}.png", True)
        ice = ice_right(im)
        up = pane_up(im)
        print(
            f"pane {int(up)} ice={ice:.3f} mapview={int(looks_like_map_view(im))} node={raw_status().get('node_name')}",
            flush=True,
        )
        last = (path, im)
        if up or ice >= 0.20:
            shot(f"pane-{n:02d}-tv.png", False)
            return path, im
        time.sleep(0.25)
    if last:
        shot("pane-last-tv.png", False)
        return last
    raise SystemExit("GamePad course pane did not appear")


def pad_lines():
    if not os.path.isfile(LOG):
        return ""
    with open(LOG, encoding="utf-8", errors="replace") as fh:
        lines = [line.rstrip() for line in fh if "[pad]" in line]
    return "\n".join(lines[-20:])


def main():
    os.makedirs(OUT, exist_ok=True)
    write_settings()
    os.environ["NSMBU_DRC_MODE"] = "gamepad"
    open_game()
    reach_cards()
    pick_boost_mode()
    boot = wait_map()
    print(
        f"boot map node={boot.get('node_name')} lock={boot.get('map_lock')} "
        f"x={boot.get('map_x')} node_x={boot.get('node_x')}",
        flush=True,
    )
    shot("boot-map-drc.png", True)
    shot("boot-map-tv.png", False)
    leave_map_view()
    session.press("A", frames=16)
    path, im = wait_pane()
    shot("boot-pane-tv.png", False)
    if pane_up(im) or ice_right(im) >= 0.20:
        print("pane opened on the boot map node", flush=True)
    else:
        session.goto("8-1")
        wait_course()
        shot("course-drc.png", True)
        shot("course-tv.png", False)
        session.leave()
        full = wait_map()
        print(
            f"map node={full.get('node_name')} lock={full.get('map_lock')} "
            f"x={full.get('map_x')} node_x={full.get('node_x')}",
            flush=True,
        )
        print(pad_lines(), flush=True)
        time.sleep(2.0)
        path, im = shot("moat-map-drc.png", True)
        shot("moat-map-tv.png", False)
        crop_right(im, os.path.join(OUT, "moat-map-drc-right.png"))
        im = leave_map_view()
        if pane_up(im) or ice_right(im) >= 0.20:
            print("pane already on the map", flush=True)
            path = os.path.join(OUT, "map-view-check.png")
        else:
            session.press("A", frames=16)
            path, im = wait_pane()
            shot("pane-tv.png", False)
            if looks_like_map_view(im):
                leave_map_view()
                session.press("A", frames=20)
                path, im = wait_pane()
                shot("pane-tv-2.png", False)
    shot("moat-tv.png", False)
    crop_right(im, os.path.join(OUT, "moat-drc-right.png"))
    dump = session.debug_dump()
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


if __name__ == "__main__":
    try:
        main()
    except BaseException:
        try:
            session.close()
        except Exception:
            pass
        raise
    else:
        session.close()
