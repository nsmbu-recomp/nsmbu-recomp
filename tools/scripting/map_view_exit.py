"""Open Map View on the world map, then press L again.

The zoomed view shows Hide Posts. After the second L the wide map is back
and that prompt is gone. A third L opens the zoom again.

    python tools/scripting/map_view_exit.py -s mapview
"""
import os
import sys
import time

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "lib"))
import nsmbu
import tmpdir

session = nsmbu.session("mapview")
OUT = tmpdir.path("map-view-exit")
os.makedirs(OUT, exist_ok=True)


def log(msg):
    line = time.strftime("%H:%M:%S") + " " + str(msg)
    print(line, flush=True)


def raw_status():
    return session.exchange({"cmd": "status"})


def reach_map():
    log("open")
    print(session.open(), flush=True)
    presses = 0
    deadline = time.time() + 150
    last_press = 0.0
    last_log = 0.0
    seen = ""
    while time.time() < deadline:
        st = raw_status()
        session.pulse(st)
        scene = st.get("scene") or ""
        node = st.get("node_name") or ""
        now = time.time()
        mark = "{}:{}".format(scene, node)
        if mark != seen or now - last_log > 5:
            log("boot scene={} node={} map={} course={}".format(
                scene or "-", node or "-", st.get("map"), st.get("course")))
            seen = mark
            last_log = now
        if node and scene in ("Map", "CourseSelect"):
            time.sleep(2.0)
            return st
        # Boot, the title, and file select do not always report a scene name.
        # Keep confirming until a course node exists.
        if scene != "Boot" and presses < 40 and now - last_press > 1.4:
            session.press("A", frames=12)
            presses += 1
            last_press = now
            if presses in (1, 8, 16):
                shot("00-boot-{}.png".format(presses))
        time.sleep(0.3)
    shot("00-stuck.png")
    raise nsmbu.GameError("world map did not open")


def shot(name):
    path = os.path.join(OUT, name)
    session.screenshot(path)
    log("shot {} {}".format(name, session.status()))
    return path


def main():
    reach_map()
    shot("01-map.png")
    session.press("L", frames=25)
    time.sleep(1.5)
    shot("02-zoom.png")
    time.sleep(0.4)
    session.press("L", frames=25)
    time.sleep(1.5)
    shot("03-after-l.png")
    time.sleep(0.4)
    session.press("L", frames=25)
    time.sleep(1.5)
    shot("04-reopen.png")
    text = session.log(tag="mapview", lines=30)
    print(text, flush=True)
    with open(os.path.join(OUT, "mapview.log"), "w", encoding="utf-8") as handle:
        handle.write(text + "\n")
    session.close()
    log("closed")


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        log("FAIL {}".format(exc))
        try:
            session.close()
        except Exception:
            pass
        raise
