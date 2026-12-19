"""GamePad course pane on the world map.

    python tools/scripting/gamepad_ui_overlay.py -s gpui

Boots GamePad only at 1440p, picks 1 Player, opens the world map, and
presses A on the node. The GamePad scan should show the parchment course
pane across the picture. The check fails when that pane is missing, or
when a strip of the 3D map stays visible past the pane on the right.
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
    if os.path.isfile(path):
        os.remove(path)
    session.exchange({"cmd": "screenshot", "path": path, "drc": drc})
    im = open_png(path)
    print(f"shot {path} {im.size[0]}x{im.size[1]} drc={int(drc)}", flush=True)
    return path, im


def parchment_pixel(rgb):
    r, g, b = rgb
    return r > 190 and g > 190 and b > 180 and abs(r - g) < 25 and abs(g - b) < 30


def parchment_up(im):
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


def read_log():
    if not os.path.isfile(LOG):
        raise SystemExit(f"missing log {LOG}")
    with open(LOG, encoding="utf-8", errors="replace") as fh:
        return fh.read()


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


def looks_like_cards(im):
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


def reach_cards():
    deadline = time.time() + 100
    last_press = 0.0
    saw_files = False
    n = 0
    while time.time() < deadline:
        st = raw_status()
        session.pulse(st)
        print(f"boot scene={st.get('scene') or '-'} pack={st.get('pack')}", flush=True)
        n += 1
        _path, im = shot(f"boot-{n:02d}.png", True)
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


def pick_one_player():
    press_a()
    shot("after-one-player.png", True)
    for i in range(8):
        press_a()
        shot(f"after-one-a-{i+1:02d}.png", True)
        st = raw_status()
        if st.get("node_name"):
            return st
    raise SystemExit("world map did not open after 1 Player")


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


def leave_map_view():
    session.press("B", frames=12)
    time.sleep(1.0)
    shot("after-map-b.png", True)


def open_course_pane():
    session.press("A", frames=14)
    time.sleep(1.2)
    shot("after-node-a.png", True)


def wait_parchment(timeout=40):
    deadline = time.monotonic() + timeout
    n = 0
    while time.monotonic() < deadline:
        n += 1
        path, im = shot(f"wait-drc-{n:02d}.png", True)
        print(f"parchment {int(parchment_up(im))} {raw_status().get('node_name')}", flush=True)
        if parchment_up(im):
            return path, im
        time.sleep(0.8)
    raise SystemExit("GamePad course pane did not appear")


def main():
    os.makedirs(OUT, exist_ok=True)
    write_settings()
    os.environ["NSMBU_DRC_MODE"] = "gamepad"
    open_game()
    reach_cards()
    pick_one_player()
    full = wait_map()
    print(f"map node {full.get('node_name')}", flush=True)
    shot("map-wide-drc.png", True)
    shot("map-wide-tv.png", False)
    leave_map_view()
    open_course_pane()
    wait_parchment()
    drc_path, drc = shot("map-drc.png", True)
    tv_path, tv = shot("map-tv.png", False)
    crop_right(drc, os.path.join(OUT, "map-drc-right.png"))
    crop_right(tv, os.path.join(OUT, "map-tv-right.png"))
    edge, strip, frac = right_strip(drc)
    print(
        f"drc parchment right={edge} strip={strip} frac={frac:.3f} size={drc.size}",
        flush=True,
    )
    log = read_log()
    if "[pad] role GamePad player" not in log:
        raise SystemExit("1 Player never reached GamePad player")
    if drc.size[0] < 800 or drc.size[1] < 400:
        raise SystemExit(f"GamePad scan too small {drc.size}")
    if not parchment_up(drc):
        raise SystemExit("GamePad scan is not the parchment course pane")
    if frac >= 0.04:
        raise SystemExit(
            f"GamePad course pane leaves a right-side strip {strip}px ({frac:.1%}) at x={edge}"
        )
    print("GamePad course pane covers the right side", flush=True)
    print(f"shots {drc_path} {tv_path}", flush=True)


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
