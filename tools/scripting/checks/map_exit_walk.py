"""Walk from the 100% save start onto course 1-2, quit from the pause menu, and hold the stick.

Run checks/map_exit_open.py after this one finishes.

    nsmbu-agent py -s NAME checks/map_exit_walk.py

nsmbu.status() includes node_name, map_lock, map_x, and node_x.
A 90-frame stick from W1M0 walks past W102 and stops on W1K1. This script uses short steps.
"""
import json
import os
import re
import time

import nsmbu
import tmpdir

OUT = tmpdir.path("exit-match")
COURSE_NODE = re.compile(r"W(\d)(\d{2})\Z")
os.makedirs(OUT, exist_ok=True)

results = {"walk": []}


def log(msg):
    line = time.strftime("%H:%M:%S") + " " + str(msg)
    print(line, flush=True)
    with open(os.path.join(OUT, "progress.log"), "a", encoding="utf-8") as handle:
        handle.write(line + "\n")


def snap(st):
    return {
        "scene": st.scene,
        "course": st.course,
        "map": st.map,
        "pack": st.pack,
        "node_name": st.node_name,
        "node": st.node,
        "map_title": st.map_title,
        "map_lock": st.map_lock,
        "map_x": st.map_x,
        "map_y": st.map_y,
        "node_x": st.node_x,
        "node_y": st.node_y,
        "map_players": st.map_players,
        "player": st.player,
    }


def brief(st):
    if not st:
        return "none"
    player = st.player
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
        frame=st.frame,
        scene=st.scene,
        course=st.course,
        map=st.map,
        node=st.node_name,
        idx=st.node,
        title=st.map_title,
        lock=st.map_lock,
        map_x=st.map_x,
        map_y=st.map_y,
        node_x=st.node_x,
        node_y=st.node_y,
        players=st.map_players,
        player=shown,
    )


def wait_frames(n, timeout=30):
    nsmbu.wait_frames(n, timeout=timeout)
    return nsmbu.status()


def map_settled(st):
    try:
        players = int(st.map_players)
    except (TypeError, ValueError):
        players = 0
    return bool(st.map) and bool(st.node_name) and players >= 1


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
            st.scene, st.course, st.map, path
        )
    )
    print(nsmbu.status(), flush=True)
    saved = nsmbu.screenshot(path)
    log("wrote {}".format(saved))
    return saved


def save_results():
    path = os.path.join(OUT, "result.json")
    with open(path, "w", encoding="utf-8") as handle:
        json.dump(results, handle, indent=2, default=str)
    log("wrote {}".format(path))


def note_step(label, st):
    row = {
        "label": label,
        "node_name": st.node_name,
        "node": st.node,
        "map_title": st.map_title,
        "map_lock": st.map_lock,
        "map_x": st.map_x,
        "map_y": st.map_y,
        "node_x": st.node_x,
        "node_y": st.node_y,
    }
    results["walk"].append(row)
    log("{} {}".format(label, brief(st)))
    return course_pack(st.node_name)


def creep(x, y, steps, frames, label):
    last = nsmbu.status()
    stalled = 0
    for index in range(steps):
        before_x = num(last.map_x)
        before_y = num(last.map_y)
        nsmbu.stick(x, y, frames=frames)
        last = wait_frames(frames + 6)
        pack = note_step("{} {}".format(label, index + 1), last)
        if pack:
            return last, pack
        after_x = num(last.map_x)
        after_y = num(last.map_y)
        moved = False
        if before_x is not None and after_x is not None and abs(after_x - before_x) > 8:
            moved = True
        if before_y is not None and after_y is not None and abs(after_y - before_y) > 8:
            moved = True
        if not moved:
            stalled += 1
            if stalled >= 2:
                log("{} stalled on {}".format(label, last.node_name))
                return last, None
        else:
            stalled = 0
        # W102 is the known course at x=-4960 on this road. Stop there and let the node catch up.
        if after_x is not None and -5080 <= after_x <= -4860 and abs((num(last.map_y) or 0) - 57.53) < 30:
            log("pause near W102 x")
            last = wait_frames(60)
            pack = note_step("{} pause".format(label), last)
            if pack:
                return last, pack
    return last, None


def reach_map():
    log("open()")
    print(nsmbu.open(), flush=True)
    first = nsmbu.status()
    log("listening {}".format(brief(first)))

    a_presses = 0
    goto_tries = 0
    deadline = time.time() + 150
    reached = False
    while time.time() < deadline:
        st = nsmbu.status()
        scene = st.scene or ""
        log("boot {}".format(brief(st)))
        if scene == "FileSelect" and a_presses < 4:
            nsmbu.press("A", frames=20)
            a_presses += 1
            log("file select A {}".format(a_presses))
            print(nsmbu.status(), flush=True)
            wait_frames(40)
            continue
        if scene and scene != "Boot":
            try:
                nsmbu.goto("map")
                reached = True
                log("goto map ok")
                print(nsmbu.status(), flush=True)
                break
            except nsmbu.GameError as exc:
                goto_tries += 1
                log("goto map failed ({}): {}".format(goto_tries, exc))
                if goto_tries >= 4:
                    results["stop"] = "goto map failed: {} {}".format(exc, brief(st))
                    return None
                nsmbu.press("A", frames=20)
                wait_frames(40)
            continue
        wait_frames(18)
    if not reached:
        st = nsmbu.status()
        results["stop"] = "scene stayed Boot or empty: {}".format(brief(st))
        results["last"] = snap(st)
        return None

    nsmbu.wait_map(timeout=60)
    st = wait_frames(90)
    results["map_start"] = snap(st)
    log("map start {}".format(brief(st)))
    if st.node_name != "W1M0":
        results["stop"] = "expected W1M0, found {!r}".format(st.node_name)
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
        nsmbu.press("A", frames=20)
        presses += 1
        log("enter A {}".format(presses))
        print(nsmbu.status(), flush=True)
        try:
            nsmbu.wait_course(timeout=2)
            entered = nsmbu.status()
            break
        except nsmbu.GameError:
            continue
    if not entered:
        remain = max(5.0, deadline - time.time())
        nsmbu.wait_course(timeout=remain)
        entered = nsmbu.status()
    results["manual_a_presses"] = presses
    results["manual_course"] = snap(entered)
    log("manual course {}".format(brief(entered)))
    print(nsmbu.status(), flush=True)
    return entered


def settle_exit(label):
    nsmbu.wait_map(timeout=75)
    st = wait_frames(90)
    if not map_settled(st):
        log("{} drifted after 90 frames: {}".format(label, brief(st)))
        nsmbu.wait_map(timeout=30)
        st = wait_frames(90)
    return st


def course_still(st):
    return bool(st.course) and isinstance(st.player, dict)


def player_xy(st):
    player = st.player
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
    before = player_xy(nsmbu.status())
    log("pause {}".format(label))
    nsmbu.press("Plus", frames=10)
    wait_frames(90)
    if moved_far(before, player_xy(nsmbu.status())):
        raise TimeoutError("plus did not open the pause menu")
    shot(os.path.join(OUT, "{}-pause.png".format(label)), nsmbu.status())
    nsmbu.stick(0, -1, frames=12)
    wait_frames(30)
    shot(os.path.join(OUT, "{}-quit.png".format(label)), nsmbu.status())
    nsmbu.press("A", frames=16)
    wait_frames(70)
    shot(os.path.join(OUT, "{}-prompt.png".format(label)), nsmbu.status())
    nsmbu.press("Right", frames=12)
    wait_frames(25)
    nsmbu.press("A", frames=16)
    log("menu confirm {}".format(label))
    nsmbu.wait_map(timeout=20)
    st = nsmbu.status()
    if course_still(st):
        raise TimeoutError("{} still in course {}".format(label, brief(st)))
    return st


def capture_exit(label, png):
    st = menu_quit(label)
    log("menu {}".format(label))
    print(nsmbu.status(), flush=True)
    st = settle_exit(label + "-exit")
    path = os.path.join(OUT, png)
    shot(path, st)
    st = nsmbu.status()
    log("{} settled {}".format(label, brief(st)))
    return snap(st)


def capture_moved(label, png):
    nsmbu.stick(1, 0, frames=90)
    log("stick {}".format(label))
    st = wait_frames(100)
    path = os.path.join(OUT, png)
    shot(path, st)
    st = nsmbu.status()
    log("{} moved {}".format(label, brief(st)))
    return snap(st)


try:
    start = reach_map()
    save_results()
    if start:
        found, pack = walk_to_course(start)
        save_results()
        if pack:
            results["course_node"] = snap(found)
            results["pack"] = pack
            log("course node {} pack {}".format(found.node_name, pack))
            wait_frames(30)
            shot(os.path.join(OUT, "course-node.png"), nsmbu.status())

            enter_course()
            results["manual_exit"] = capture_exit("manual", "manual-exit.png")
            results["manual_moved"] = capture_moved("manual", "manual-moved.png")
            save_results()

            nsmbu.close()
            log("closed after manual")
            results["manual_closed"] = True
            log("next script is map_exit_open.py for pack {}".format(pack))
except Exception as exc:
    log("ERROR {}: {}".format(type(exc).__name__, exc))
    results["error"] = "{}: {}".format(type(exc).__name__, exc)
    try:
        last = nsmbu.status()
        results["last"] = snap(last)
        log("last {}".format(brief(last)))
    except Exception as late:
        results["last_error"] = str(late)
finally:
    save_results()
    try:
        nsmbu.close()
        log("final close")
    except Exception as exc:
        log("final close: {}".format(exc))
