"""Boot GamePad only and dump the controller cards.

    python tools/scripting/gamepad_boost_cards.py -s gpui

Leaves the game open on the boot cards so the 1-5 Players choice can be seen.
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


def write_settings():
    user = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", session.name)
    os.makedirs(user, exist_ok=True)
    src = os.path.join(nsmbu.ROOT, "nsmbu", "settings.ini")
    dst = os.path.join(user, "settings.ini")
    lines = []
    if os.path.isfile(src):
        with open(src, encoding="utf-8") as fh:
            lines = fh.readlines()
    keys = {"drcMode": "gamepad", "resScale": "2", "audioMute": "1", "fxaa": "1"}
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
    print(f"shot {path} {im.size[0]}x{im.size[1]}", flush=True)
    return path


def raw_status():
    return session.exchange({"cmd": "status"})


def main():
    os.makedirs(OUT, exist_ok=True)
    write_settings()
    os.environ["NSMBU_DRC_MODE"] = "gamepad"
    session.open()
    presses = 0
    last_scene = None
    last_press = 0.0
    deadline = time.time() + 120
    n = 0
    while time.time() < deadline:
        st = raw_status()
        session.pulse(st)
        scene = st.get("scene") or ""
        now = time.time()
        if scene != last_scene:
            n += 1
            print(f"scene {scene} {st}", flush=True)
            time.sleep(1.0)
            shot(f"cards-{n:02d}-{scene or 'none'}.png", True)
            last_scene = scene
        if scene in ("Map", "CourseSelect") and st.get("node_name"):
            shot("cards-map.png", True)
            print("reached map", st.get("node_name"), flush=True)
            return
        if scene not in ("", "Boot", "Flow") and presses < 24 and now - last_press > 1.6:
            session.press("A", frames=12)
            presses += 1
            last_press = now
            time.sleep(0.8)
            n += 1
            shot(f"cards-press-{presses:02d}.png", True)
        time.sleep(0.25)
    raise SystemExit("boot cards probe timed out")


if __name__ == "__main__":
    main()
