"""Walk from the 100% save start onto course 1-2, quit from the pause menu, and hold the stick.

Run this before tools/scripting/map_exit_open.py. The name after -s must match SESSION.

    just scripting -s exitmatch tools/scripting/map_exit_walk.py

just scripting injects open, close, status, press, stick, leave, goto, screenshot, and GameError.
open replaces the builtin, so this file reads paths with builtins.open.
status() omits map fields. raw_status posts {"cmd":"status"} for node_name, map_lock, map_x, and node_x.
A 90-frame stick from W1M0 walks past W102 and stops on W1K1. This script uses short steps.
"""
import builtins
import json
import os
import re
import time
import urllib.error
import urllib.request

import tmpdir

SESSION = "exitmatch"
OUT = tmpdir.path("exit-match")
URL_PATH = tmpdir.path("agent-{}.url".format(SESSION))
COURSE_NODE = re.compile(r"W(\d)(\d{2})\Z")
os.makedirs(OUT, exist_ok=True)

results = {"walk": []}


def log(msg):
    line = time.strftime("%H:%M:%S") + " " + str(msg)
    print(line, flush=True)
    with builtins.open(os.path.join(OUT, "progress.log"), "a", encoding="utf-8") as handle:
        handle.write(line + "\n")


def raw_status():
    url = builtins.open(URL_PATH, encoding="utf-8").read().strip()
    req = urllib.request.Request(
        url,
        data=json.dumps({"cmd": "status"}).encode(),
        headers={"Content-Type": "application/json"},
        method="POST",
    )
    try:
        with urllib.request.urlopen(req, timeout=15) as resp:
            body = json.loads(resp.read().decode())
    except urllib.error.HTTPError as exc:
        raw = exc.read().decode()
        try:
            body = json.loads(raw)
        except json.JSONDecodeError:
            raise GameError(raw or "HTTP {}".format(exc.code))
    if body.get("ok") is False:
        raise GameError(body.get("error") or "status failed")
    return body


def read_status():
    last = None
    for _ in range(5):
        try:
            return raw_status()
        except Exception as exc:
            last = exc
            log("status error: {}".format(exc))
            time.sleep(0.3)
    raise GameError("status failed: {}".format(last))


def brief(st):
    if not st:
        return "none"
    player = st.get("player")
    if isinstance(player, dict):
        shown = "({},{},{})".format(player.get("x"), player.get("y"), player.get("z"))
    else:
        shown = "none"
    return (
        "frame={frame} scene={scene} course={course} map={map} "
        "node={node} idx={idx} title={title} lock={lock} "
        "map_x={map_x} map_y={map_y} node_x={node_x} node_y={node_y} "
        "players={players} player={player}"
    ).format(
        frame=st.get("frame"),
        scene=st.get("scene"),
        course=st.get("course"),
        map=st.get("map"),
        node=st.get("node_name"),
        idx=st.get("node"),
        title=st.get("map_title"),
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


def player_dict(st):
    return isinstance(st.get("player"), dict)


def course_up(st):
    return bool(st.get("course")) and player_dict(st)


def map_settled(st):
    try:
        players = int(st.get("map_players"))
    except (TypeError, ValueError):
        players = 0
    return bool(st.get("map")) and bool(st.get("node_name")) and players >= 1


def course_pack(name):
    match = COURSE_NODE.fullmatch(name or "")
    if not match:
        return None
    world = int(match.group(1))
    course = int(match.group(2))
    if world < 1 or course < 1:
        return None
    return "{}-{}".format(world, course)


def num(value):
    try:
        return float(value)
    except (TypeError, ValueError):
        return None


def shot(path, st):
    log(
        "judge scene={} course={} map={} then {}".format(
            st.get("scene"), st.get("course"), st.get("map"), path
        )
    )
    print(status(), flush=True)
    saved = screenshot(path)
    log("wrote {}".format(saved))
    return saved


def save_results():
    path = os.path.join(OUT, "result.json")
    with builtins.open(path, "w", encoding="utf-8") as handle:
        json.dump(results, handle, indent=2, default=str)
    log("wrote {}".format(path))


def note_step(label, st):
    row = {
        "label": label,
        "node_name": st.get("node_name"),
        "node": st.get("node"),
        "map_title": st.get("map_title"),
        "map_lock": st.get("map_lock"),
        "map_x": st.get("map_x"),
        "map_y": st.get("map_y"),
        "node_x": st.get("node_x"),
        "node_y": st.get("node_y"),
    }
    results["walk"].append(row)
    log("{} {}".format(label, brief(st)))
    return course_pack(st.get("node_name"))


def creep(x, y, steps, frames, label):
    last = read_status()
    stalled = 0
    for index in range(steps):
        before_x = num(last.get("map_x"))
        before_y = num(last.get("map_y"))
        stick(x, y, frames=frames)
        last = wait_frames(frames + 6)
        pack = note_step("{} {}".format(label, index + 1), last)
        if pack:
            return last, pack
        after_x = num(last.get("map_x"))
        after_y = num(last.get("map_y"))
        moved = False
        if before_x is not None and after_x is not None and abs(after_x - before_x) > 8:
            moved = True
        if before_y is not None and after_y is not None and abs(after_y - before_y) > 8:
            moved = True
        if not moved:
            stalled += 1
            if stalled >= 2:
                log("{} stalled on {}".format(label, last.get("node_name")))
                return last, None
        else:
            stalled = 0
        # W102 is the known course at x=-4960 on this road. Stop there and let the node catch up.
        if after_x is not None and -5080 <= after_x <= -4860 and abs((num(last.get("map_y")) or 0) - 57.53) < 30:
            log("pause near W102 x")
            last = wait_frames(60)
            pack = note_step("{} pause".format(label), last)
            if pack:
                return last, pack
    return last, None


def reach_map():
    log("open()")
    print(open(), flush=True)
    first = read_status()
    results["boot_pid"] = first.get("pid")
    try:
        results["exe"] = os.readlink("/proc/{}/exe".format(int(first["pid"])))
    except Exception as exc:
        results["exe_error"] = str(exc)
    log("listening {}".format(brief(first)))

    a_presses = 0
    goto_tries = 0
    deadline = time.time() + 150
    reached = False
    while time.time() < deadline:
        st = read_status()
        scene = st.get("scene") or ""
        log("boot {}".format(brief(st)))
        if scene == "FileSelect" and a_presses < 4:
            press("A", frames=20)
            a_presses += 1
            log("file select A {}".format(a_presses))
            print(status(), flush=True)
            wait_frames(40)
            continue
        if scene and scene != "Boot":
            try:
                goto("map")
                reached = True
                log("goto map ok")
                print(status(), flush=True)
                break
            except GameError as exc:
                goto_tries += 1
                log("goto map failed ({}): {}".format(goto_tries, exc))
                if goto_tries >= 4:
                    results["stop"] = "goto map failed: {} {}".format(exc, brief(st))
                    return None
                press("A", frames=20)
                wait_frames(40)
            continue
        time.sleep(0.3)
    if not reached:
        st = read_status()
        results["stop"] = "scene stayed Boot or empty: {}".format(brief(st))
        results["last"] = st
        return None

    st = poll(60, "map-entry", lambda row: bool(row.get("map")) and bool(row.get("node_name")))
    st = wait_frames(90)
    results["map_start"] = st
    log("map start {}".format(brief(st)))
    if st.get("node_name") != "W1M0":
        results["stop"] = "expected W1M0, found {!r}".format(st.get("node_name"))
        return None
    log("confirmed W1M0")
    return st


def walk_to_course(start):
    found, pack = creep(1, 0, 14, 18, "right")
    if pack:
        return found, pack
    # Right from W1M0 reaches W1K1 and stops. Probe the other three ways from there,
    # then short steps back along the road toward the W102 coordinate.
    for x, y, label, steps in (
        (0, 1, "up", 8),
        (0, -1, "down", 8),
        (-1, 0, "left", 14),
    ):
        found, pack = creep(x, y, steps, 18, label)
        if pack:
            return found, pack
    results["stop"] = "could not reach a W### course node from W1M0"
    return None, None


def enter_course():
    presses = 0
    entered = None
    deadline = time.time() + 90
    while time.time() < deadline and presses < 6:
        press("A", frames=20)
        presses += 1
        log("enter A {}".format(presses))
        print(status(), flush=True)
        slice_end = time.time() + 2.0
        while time.time() < slice_end:
            st = read_status()
            if course_up(st):
                entered = st
                break
            time.sleep(0.2)
        if entered:
            break
    if not entered:
        remain = max(5.0, deadline - time.time())
        entered = poll(remain, "manual-course", course_up)
    results["manual_a_presses"] = presses
    results["manual_course"] = entered
    log("manual course {}".format(brief(entered)))
    print(status(), flush=True)
    return entered


def settle_exit(label):
    st = poll(75, label, map_settled)
    st = wait_frames(90)
    if not map_settled(st):
        log("{} drifted after 90 frames: {}".format(label, brief(st)))
        st = poll(30, label + "-again", map_settled)
        st = wait_frames(90)
    return st


def course_still(st):
    return bool(st.get("course")) and isinstance(st.get("player"), dict)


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
    press("Plus", frames=10)
    wait_frames(90)
    if moved_far(before, player_xy(read_status())):
        raise TimeoutError("plus did not open the pause menu")
    shot(os.path.join(OUT, "{}-pause.png".format(label)), read_status())
    stick(0, -1, frames=12)
    wait_frames(30)
    shot(os.path.join(OUT, "{}-quit.png".format(label)), read_status())
    press("A", frames=16)
    wait_frames(70)
    shot(os.path.join(OUT, "{}-prompt.png".format(label)), read_status())
    press("Right", frames=12)
    wait_frames(25)
    press("A", frames=16)
    log("menu confirm {}".format(label))
    return poll(20, label + "-menu", lambda row: map_settled(row) and not course_still(row))


def capture_exit(label, png):
    st = menu_quit(label)
    log("menu {}".format(label))
    print(status(), flush=True)
    st = settle_exit(label + "-exit")
    path = os.path.join(OUT, png)
    shot(path, st)
    st = read_status()
    log("{} settled {}".format(label, brief(st)))
    return st


def capture_moved(label, png):
    stick(1, 0, frames=90)
    log("stick {}".format(label))
    st = wait_frames(100)
    path = os.path.join(OUT, png)
    shot(path, st)
    st = read_status()
    log("{} moved {}".format(label, brief(st)))
    return st


def main():
    start = reach_map()
    save_results()
    if not start:
        return
    found, pack = walk_to_course(start)
    save_results()
    if not pack:
        return
    results["course_node"] = found
    results["pack"] = pack
    log("course node {} pack {}".format(found.get("node_name"), pack))
    wait_frames(30)
    shot(os.path.join(OUT, "course-node.png"), read_status())

    enter_course()
    results["manual_exit"] = capture_exit("manual", "manual-exit.png")
    results["manual_moved"] = capture_moved("manual", "manual-moved.png")
    save_results()

    close()
    log("closed after manual")
    results["manual_closed"] = True
    log("next script is map_exit_open.py for pack {}".format(pack))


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
        close()
        log("final close")
    except Exception as exc:
        log("final close: {}".format(exc))
