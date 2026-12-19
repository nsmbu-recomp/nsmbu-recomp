"""Boot GamePad only to the world map and dump both scans.

    python tools/scripting/gamepad_map_boot.py -s gpui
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
    keys = {
        "drcMode": "gamepad",
        "resScale": "2",
        "audioMute": "1",
        "fxaa": "1",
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


def reach_map():
    presses = 0
    deadline = time.time() + 150
    last_press = 0.0
    last_log = 0.0
    titled = False
    while time.time() < deadline:
        st = raw_status()
        session.pulse(st)
        scene = st.get("scene") or ""
        node = st.get("node_name") or ""
        now = time.time()
        if now - last_log > 2:
            print(f"boot scene={scene or '-'} node={node or '-'} map={st.get('map')}", flush=True)
            last_log = now
        if scene == "Title" and not titled:
            time.sleep(1.5)
            shot("boot-title-drc.png", True)
            shot("boot-title-tv.png", False)
            titled = True
        if node and scene in ("Map", "CourseSelect"):
            time.sleep(2.0)
            return st
        if scene != "Boot" and presses < 40 and now - last_press > 1.4:
            session.press("A", frames=12)
            presses += 1
            last_press = now
        time.sleep(0.3)
    raise SystemExit("world map did not open")


def main():
    os.makedirs(OUT, exist_ok=True)
    write_settings()
    os.environ["NSMBU_DRC_MODE"] = "gamepad"
    deadline = time.monotonic() + 20
    last = None
    while time.monotonic() < deadline:
        try:
            session.open()
            break
        except OSError as exc:
            last = exc
            if getattr(exc, "errno", None) != 26:
                raise
            time.sleep(0.5)
    else:
        raise SystemExit(f"game binary stayed busy: {last}")
    st = reach_map()
    print(f"map node {st.get('node_name')} world {st.get('world')}", flush=True)
    shot("boot-map-drc.png", True)
    shot("boot-map-tv.png", False)
    print("map scans written", flush=True)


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
