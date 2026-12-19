"""Probe the GamePad course pane on Meteor Moat as the GamePad player.

    python tools/scripting/gamepad_pane_probe.py -s gppane

Boots GamePad only at 1440p, picks 1 Player, opens 8-1, and leaves to
Meteor Moat. A on that node should show the course pane. The probe
writes GamePad and TV shots after A.
"""

import os
import sys
import time

from PIL import Image

import nsmbu

sys.path.insert(0, os.path.join(nsmbu.ROOT, "tools", "lib"))
import tmpdir

session = nsmbu.session("gppane")
OUT = tmpdir.path("gamepad-pane")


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


def press_a():
    session.press("A", frames=14)
    time.sleep(1.4)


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
        if st.get("pack") == "8-1" and st.get("course") and st.get("area"):
            time.sleep(1.0)
            return st
        time.sleep(0.25)
    raise SystemExit(f"timeout waiting for 8-1: {raw_status()}")


def reach_map():
    deadline = time.time() + 120
    last_press = 0.0
    n = 0
    while time.time() < deadline:
        st = raw_status()
        session.pulse(st)
        n += 1
        print(f"boot scene={st.get('scene') or '-'} node={st.get('node_name')}", flush=True)
        if st.get("map") and st.get("node_name") and not st.get("map_lock"):
            time.sleep(1.5)
            return st
        if time.time() - last_press > 1.5:
            press_a()
            last_press = time.time()
        time.sleep(0.3)
    raise SystemExit("world map did not open")


def main():
    os.makedirs(OUT, exist_ok=True)
    write_settings()
    os.environ["NSMBU_DRC_MODE"] = "gamepad"
    session.open()
    reach_map()
    shot("map-drc.png", True)
    shot("map-tv.png", False)
    session.goto("8-1")
    wait_course()
    shot("course-drc.png", True)
    session.leave()
    full = wait_map()
    print(
        f"moat node={full.get('node_name')} lock={full.get('map_lock')} "
        f"x={full.get('map_x')} node_x={full.get('node_x')}",
        flush=True,
    )
    shot("moat-drc.png", True)
    shot("moat-tv.png", False)
    session.press("A", frames=16)
    for i in range(20):
        shot(f"after-a-{i+1:02d}.png", True)
        time.sleep(0.2)
    shot("after-a-tv.png", False)
    session.press("Minus", frames=12)
    time.sleep(0.8)
    shot("after-minus-drc.png", True)
    session.press("A", frames=16)
    for i in range(12):
        shot(f"after-minus-a-{i+1:02d}.png", True)
        time.sleep(0.2)
    shot("after-minus-a-tv.png", False)
    print("probe done", flush=True)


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
