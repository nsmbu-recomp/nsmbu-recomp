"""Boot --open 1-2, quit from the pause menu, and hold the stick.

Run checks/map_exit_walk.py first, and wait until that game is closed.

    nsmbu-agent py -s NAME checks/map_exit_open.py

nsmbu.status() includes node_name, map_lock, map_x, and node_x.
The course can be up while scene stays Map.
Wait 90 frames after the map node appears. The first frame can be black.
"""
import json
import os
import time

import nsmbu
import tmpdir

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


def snap(st):
    return {
        "scene": st.scene,
        "course": st.course,
        "map": st.map,
        "pack": st.pack,
        "node_name": st.node_name,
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
        "frame={frame} scene={scene} course={course} map={map} pack={pack} "
        "node={node} lock={lock} map_x={map_x} map_y={map_y} "
        "node_x={node_x} node_y={node_y} players={players} player={player}"
    ).format(
        frame=st.frame,
        scene=st.scene,
        course=st.course,
        map=st.map,
        pack=st.pack,
        node=st.node_name,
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


def map_settled(st):
    try:
        players = int(st.map_players)
    except (TypeError, ValueError):
        players = 0
    return bool(st.map) and bool(st.node_name) and players >= 1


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


try:
    log("open({})".format(PACK))
    print(nsmbu.open(PACK), flush=True)
    first = nsmbu.status()
    log("listening {}".format(brief(first)))
    nsmbu.wait_course(pack=PACK, timeout=120)
    opened = nsmbu.status()
    results["open_course"] = snap(opened)
    log("open course {}".format(brief(opened)))
    print(nsmbu.status(), flush=True)

    menu_quit("open")
    log("menu open")
    print(nsmbu.status(), flush=True)
    nsmbu.wait_map(timeout=75)
    st = wait_frames(90)
    if not map_settled(st):
        log("open-exit drifted {}".format(brief(st)))
        nsmbu.wait_map(timeout=30)
        st = wait_frames(90)
    shot(os.path.join(OUT, "open-exit.png"), st)
    st = nsmbu.status()
    results["open_exit"] = snap(st)
    log("open settled {}".format(brief(st)))

    nsmbu.stick(1, 0, frames=90)
    log("stick open")
    st = wait_frames(100)
    shot(os.path.join(OUT, "open-moved.png"), st)
    st = nsmbu.status()
    results["open_moved"] = snap(st)
    log("open moved {}".format(brief(st)))
    save_results()
    nsmbu.close()
    log("closed after open")
    results["open_closed"] = True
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
