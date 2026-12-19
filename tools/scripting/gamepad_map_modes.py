"""Title, Off-TV, world map, and Map View GamePad scans.

    python tools/scripting/gamepad_map_modes.py -s gpui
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


def shot(name, drc):
    path = os.path.join(OUT, name)
    if os.path.isfile(path):
        os.remove(path)
    session.exchange({"cmd": "screenshot", "path": path, "drc": drc})
    im = open_png(path)
    print(f"shot {path} {im.size[0]}x{im.size[1]} drc={int(drc)}", flush=True)
    return path


def raw_status():
    return session.exchange({"cmd": "status"})


def wait_scene(names, timeout=80):
    deadline = time.time() + timeout
    last = 0.0
    while time.time() < deadline:
        st = raw_status()
        session.pulse(st)
        scene = st.get("scene") or ""
        if time.time() - last > 2:
            print(f"wait scene={scene or '-'} node={st.get('node_name')}", flush=True)
            last = time.time()
        if scene in names:
            return st
        time.sleep(0.3)
    raise SystemExit(f"scene not in {names}")


def reach_map():
    presses = 0
    deadline = time.time() + 150
    last_press = 0.0
    while time.time() < deadline:
        st = raw_status()
        session.pulse(st)
        scene = st.get("scene") or ""
        node = st.get("node_name") or ""
        if node and scene in ("Map", "CourseSelect"):
            time.sleep(2.0)
            return st
        if scene != "Boot" and presses < 40 and time.time() - last_press > 1.4:
            session.press("A", frames=12)
            presses += 1
            last_press = time.time()
        time.sleep(0.3)
    raise SystemExit("world map did not open")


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


def main():
    os.makedirs(OUT, exist_ok=True)
    write_settings()
    os.environ["NSMBU_DRC_MODE"] = "gamepad"
    open_game()
    wait_scene(("Title", "FileSelect", "Map", "CourseSelect"), timeout=90)
    time.sleep(1.5)
    shot("mode-title-drc.png", True)
    shot("mode-title-tv.png", False)
    print("press Minus", flush=True)
    session.press("Minus", frames=30)
    time.sleep(2.0)
    shot("mode-minus-drc.png", True)
    shot("mode-minus-tv.png", False)
    st = reach_map()
    print(f"map node {st.get('node_name')}", flush=True)
    shot("mode-map-drc.png", True)
    shot("mode-map-tv.png", False)
    print("press L", flush=True)
    session.press("L", frames=25)
    time.sleep(2.0)
    shot("mode-mapview-drc.png", True)
    shot("mode-mapview-tv.png", False)
    print("mode scans written", flush=True)


if __name__ == "__main__":
    try:
        main()
    except Exception:
        try:
            session.close()
        except Exception:
            pass
        raise
    else:
        session.close()
