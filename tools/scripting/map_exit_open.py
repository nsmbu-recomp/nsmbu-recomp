"""Boot --open 1-2, quit from the pause menu, and hold the stick.

Run tools/scripting/map_exit_walk.py first, and wait until that game is closed.

    python tools/scripting/map_exit_open.py

session.status() omits map fields. raw_status uses session.exchange for node_name, map_lock, map_x, and node_x.
The course can be up while scene stays Map.
Wait 90 frames after the map node appears. The first frame can be black.
"""
import json
import os
import sys
import time

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "lib"))
import nsmbu
import tmpdir

SESSION = "exitmatch"
session = nsmbu.session(SESSION)
OUT = tmpdir.path("exit-match")
PACK = "1-2"

os.makedirs(OUT, exist_ok=True)
_result_path = os.path.join(OUT, "result.json")
if os.path.isfile(_result_path):
    with open(_result_path, encoding="utf-8") as handle:
        results = json.load(handle)
else:
    results = {}
results.pop("error", None)
results.pop("last_error", None)
results.pop("stop", None)


def log(msg):
    line = time.strftime("%H:%M:%S") + " " + str(msg)
    print(line, flush=True)
    with open(os.path.join(OUT, "progress.log"), "a", encoding="utf-8") as handle:
        handle.write(line + "\n")


def raw_status():
    return session.exchange({"cmd": "status"})


def read_status():
    last = None
    for _ in range(5):
        try:
            return raw_status()
        except Exception as exc:
            last = exc
            log("status error: {}".format(exc))
            time.sleep(0.3)
    raise nsmbu.GameError("status failed: {}".format(last))


def brief(st):
    if not st:
        return "none"
    player = st.get("player")
    if isinstance(player, dict):
        shown = "({},{},{})".format(player.get("x"), player.get("y"), player.get("z"))
    else:
        shown = "none"
    return (
        "frame={frame} scene={scene} course={course} map={map} pack={pack} "
        "node={node} lock={lock} map_x={map_x} map_y={map_y} "
        "node_x={node_x} node_y={node_y} players={players} player={player}"
    ).format(
        frame=st.get("frame"),
        scene=st.get("scene"),
        course=st.get("course"),
        map=st.get("map"),
        pack=st.get("pack"),
        node=st.get("node_name"),
        lock=st.get("map_lock"),
        map_x=st.get("map_x"),
        map_y=st.get("map_y"),
        node_x=st.get("node_x"),
        node_y=st.get("node_y"),
        players=st.get("map_players"),
        player=shown,
    )


def poll(timeout, label, pred):
    deadline = time.time() + timeout
    last = None
    last_print = 0.0
    while time.time() < deadline:
        try:
            last = raw_status()
        except Exception as exc:
            log("{} status error: {}".format(label, exc))
            time.sleep(0.3)
            continue
        now = time.time()
        if now - last_print > 2.0:
            log("{} {}".format(label, brief(last)))
            last_print = now
        if pred(last):
            log("{} ready {}".format(label, brief(last)))
            return last
        time.sleep(0.2)
    raise TimeoutError("{} timeout {}".format(label, brief(last)))


def wait_frames(n, timeout=30):
    start = read_status()
    base = int(start.get("frame") or 0)
    deadline = time.time() + timeout
    last = start
    while time.time() < deadline:
        last = read_status()
        if int(last.get("frame") or 0) >= base + n:
            return last
        time.sleep(0.05)
    log("frame wait incomplete {}".format(brief(last)))
    return last


def course_up(st):
    return bool(st.get("course")) and isinstance(st.get("player"), dict)


def course_still(st):
    return course_up(st)


def player_xy(st):
    player = st.get("player")
    if not isinstance(player, dict):
        return None
    try:
        return float(player.get("x")), float(player.get("y"))
    except (TypeError, ValueError):
        return None


def moved_far(before, after):
    if before is None or after is None:
        return False
    return abs(after[0] - before[0]) > 8 or abs(after[1] - before[1]) > 8


def menu_quit(label):
    """Quit from the course pause menu. Plus is pressed once.

    Continue is the top button. The stick moves the cursor onto Quit.
    A opens the map prompt. That prompt starts on Cancel. Right selects OK, then A.
    """
    wait_frames(90)
    before = player_xy(read_status())
    log("pause {}".format(label))
    session.press("Plus", frames=10)
    wait_frames(90)
    if moved_far(before, player_xy(read_status())):
        raise TimeoutError("plus did not open the pause menu")
    shot(os.path.join(OUT, "{}-pause.png".format(label)), read_status())
    session.stick(0, -1, frames=12)
    wait_frames(30)
    shot(os.path.join(OUT, "{}-quit.png".format(label)), read_status())
    session.press("A", frames=16)
    wait_frames(70)
    shot(os.path.join(OUT, "{}-prompt.png".format(label)), read_status())
    session.press("Right", frames=12)
    wait_frames(25)
    session.press("A", frames=16)
    log("menu confirm {}".format(label))
    return poll(20, label + "-menu", lambda row: map_settled(row) and not course_still(row))


def map_settled(st):
    try:
        players = int(st.get("map_players"))
    except (TypeError, ValueError):
        players = 0
    return bool(st.get("map")) and bool(st.get("node_name")) and players >= 1


def shot(path, st):
    log(
        "judge scene={} course={} map={} then {}".format(
            st.get("scene"), st.get("course"), st.get("map"), path
        )
    )
    print(session.status(), flush=True)
    saved = session.screenshot(path)
    log("wrote {}".format(saved))
    return saved


def save_results():
    path = os.path.join(OUT, "result.json")
    with open(path, "w", encoding="utf-8") as handle:
        json.dump(results, handle, indent=2, default=str)
    log("wrote {}".format(path))


def main():
    log("open({})".format(PACK))
    print(session.open(PACK), flush=True)
    first = read_status()
    results["open_pid"] = first.get("pid")
    try:
        results["open_exe"] = os.readlink("/proc/{}/exe".format(int(first["pid"])))
    except Exception as exc:
        results["open_exe_error"] = str(exc)
    log("listening {}".format(brief(first)))
    opened = poll(120, "open-course", course_up)
    results["open_course"] = opened
    log("open course {}".format(brief(opened)))
    print(session.status(), flush=True)

    menu_quit("open")
    log("menu open")
    print(session.status(), flush=True)
    st = poll(75, "open-exit", map_settled)
    st = wait_frames(90)
    if not map_settled(st):
        log("open-exit drifted {}".format(brief(st)))
        st = poll(30, "open-exit-again", map_settled)
        st = wait_frames(90)
    shot(os.path.join(OUT, "open-exit.png"), st)
    st = read_status()
    results["open_exit"] = st
    log("open settled {}".format(brief(st)))

    session.stick(1, 0, frames=90)
    log("stick open")
    st = wait_frames(100)
    shot(os.path.join(OUT, "open-moved.png"), st)
    st = read_status()
    results["open_moved"] = st
    log("open moved {}".format(brief(st)))
    save_results()
    session.close()
    log("closed after open")
    results["open_closed"] = True


try:
    main()
except Exception as exc:
    log("ERROR {}: {}".format(type(exc).__name__, exc))
    results["error"] = "{}: {}".format(type(exc).__name__, exc)
    try:
        results["last"] = read_status()
        log("last {}".format(brief(results["last"])))
    except Exception as late:
        results["last_error"] = str(late)
finally:
    save_results()
    try:
        session.close()
        log("final close")
    except Exception as exc:
        log("final close: {}".format(exc))
