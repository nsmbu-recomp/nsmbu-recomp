"""Record entrance shaders for each story course, in one debug game.

The name after -s must match SESSION.

    NSMBU_SHADER_RECORD=/tmp/nsmbu-shader-tour/record.bin \
        just scripting -s shadertour tools/scripting/shader_tour.py

The game reads NSMBU_SHADER_RECORD. Leave NSMBU_HEADSTART, NSMBU_SHADER_WARM,
and NSMBU_BG_SHADERS unset. The script exits when one of those is set.

SHADER_TOUR_LIMIT=2 stops after two courses. A full refresh leaves it unset.

Refresh steps: docs/developer/shader-tour.md
"""
import builtins
import json
import os
import sys
import time

SESSION = "shadertour"
SIT_S = 5
MAP_SIT_S = 5


def story_pack(name):
    """True when goto accepts this pack. World is one digit, 1 through 9."""
    if len(name) < 3 or name[0] < "1" or name[0] > "9" or name[1] != "-":
        return False
    rest = name[2:]
    if not rest.isdigit():
        return False
    course = int(rest)
    return 1 <= course <= 256


def story_packs(folder):
    names = []
    for name in os.listdir(folder):
        if not name.endswith(".szs"):
            continue
        pack = name[:-4]
        if story_pack(pack):
            names.append(pack)
    names.sort(key=lambda pack: (int(pack.split("-", 1)[0]), int(pack.split("-", 1)[1])))
    return names


def repo_root():
    cwd = os.getcwd()
    if os.path.isdir(os.path.join(cwd, "tools", "lib")):
        return cwd
    raise SystemExit("run this from the repo root")


def course_folder():
    lib = os.path.join(repo_root(), "tools", "lib")
    if lib not in sys.path:
        sys.path.insert(0, lib)
    import game_versions
    game = game_versions.active_dir()
    folder = os.path.join(game, "content", "Common", "course_res_pack")
    if not os.path.isdir(folder):
        raise SystemExit("course folder missing: {}".format(folder))
    return folder


def log(line):
    text = time.strftime("%H:%M:%S") + " " + str(line)
    print(text, flush=True)
    path = os.environ.get("SHADER_TOUR_LOG")
    if not path:
        return
    with builtins.open(path, "a", encoding="utf-8") as handle:
        handle.write(text + "\n")


def write_progress(payload):
    path = os.environ.get("SHADER_TOUR_PROGRESS")
    if not path:
        return
    tmp = path + ".tmp"
    with builtins.open(tmp, "w", encoding="utf-8") as handle:
        json.dump(payload, handle)
    os.replace(tmp, path)


def refuse_env():
    record = os.environ.get("NSMBU_SHADER_RECORD", "")
    if not record or record == "0":
        raise SystemExit("Set NSMBU_SHADER_RECORD to a path outside the repo")
    if os.environ.get("NSMBU_SHADER_WARM"):
        raise SystemExit("Unset NSMBU_SHADER_WARM before this recording")
    head = os.environ.get("NSMBU_HEADSTART", "")
    if head and head != "0":
        raise SystemExit("Unset NSMBU_HEADSTART before this recording")
    if os.environ.get("NSMBU_BG_SHADERS"):
        raise SystemExit("Unset NSMBU_BG_SHADERS before this recording")
    os.makedirs(os.path.dirname(os.path.abspath(record)) or ".", exist_ok=True)
    return os.path.abspath(record)


def call_status():
    last = None
    for _ in range(8):
        try:
            return status()
        except GameError as exc:
            last = exc
            time.sleep(0.4)
    raise GameError("status failed: {}".format(last))


def poll(timeout, label, pred):
    deadline = time.time() + timeout
    last = None
    last_print = 0.0
    while time.time() < deadline:
        last = call_status()
        now = time.time()
        if now - last_print > 2.0:
            log("{} {}".format(label, last))
            last_print = now
        if pred(last):
            return last
        time.sleep(0.2)
    log("{} timeout {}".format(label, last))
    return None


def sit(seconds):
    end = time.time() + seconds
    last = call_status()
    while time.time() < end:
        time.sleep(0.5)
        last = call_status()
    return last


def reach_map():
    log("open")
    print(open(), flush=True)
    presses = 0
    tries = 0
    deadline = time.time() + 150
    while time.time() < deadline:
        st = call_status()
        scene = st.scene or ""
        log("boot {}".format(st))
        if scene == "FileSelect" and presses < 4:
            press("A", frames=20)
            presses += 1
            time.sleep(0.7)
            continue
        if scene and scene != "Boot":
            try:
                goto("map")
                log("goto map ok")
            except GameError as exc:
                tries += 1
                log("goto map failed ({}): {}".format(tries, exc))
                if tries >= 12:
                    return None
                press("A", frames=20)
                time.sleep(0.7)
                continue
            arrived = poll(60, "map", lambda row: row.scene == "Map" or row.map)
            if arrived:
                sit(MAP_SIT_S)
                return arrived
        time.sleep(0.3)
    return None


def enter_pack(pack):
    deadline = time.time() + 120
    while time.time() < deadline:
        try:
            goto(pack)
        except GameError as exc:
            text = str(exc)
            log("goto {} {}".format(pack, text))
            if "leaving course" in text or "busy" in text:
                time.sleep(0.4)
                continue
            return text
        arrived = poll(
            90,
            pack,
            lambda row, pack=pack: row.scene == "CourseTask" and row.pack == pack,
        )
        if arrived:
            sit(SIT_S)
            return None
    return "timeout"


def run():
    record = refuse_env()
    packs = story_packs(course_folder())
    limit = os.environ.get("SHADER_TOUR_LIMIT", "")
    if limit:
        packs = packs[: int(limit)]
    if not packs:
        raise SystemExit("no story packs")
    log("packs {}".format(len(packs)))
    write_progress({"phase": "boot", "done": 0, "total": len(packs), "record": record})
    if reach_map() is None:
        raise SystemExit("world map did not open")
    failed = []
    for index, pack in enumerate(packs, start=1):
        write_progress({
            "phase": "course",
            "pack": pack,
            "done": index - 1,
            "total": len(packs),
            "failed": failed,
            "record": record,
        })
        log("enter {}/{} {}".format(index, len(packs), pack))
        why = enter_pack(pack)
        if why:
            failed.append({"pack": pack, "why": why})
            log("miss {} {}".format(pack, why))
        else:
            log("saw {}/{} {}".format(index, len(packs), pack))
    write_progress({
        "phase": "done",
        "done": len(packs),
        "total": len(packs),
        "failed": failed,
        "record": record,
    })
    log("tour done courses={} failed={} record={}".format(len(packs), len(failed), record))


def main():
    if "goto" not in globals() or "open" not in globals():
        raise SystemExit(
            "Run with: just scripting -s shadertour tools/scripting/shader_tour.py"
        )
    try:
        run()
    except Exception:
        log("tour failed")
        raise
    finally:
        try:
            close()
        except Exception as exc:
            log("close: {}".format(exc))


if __name__ in ("__main__", "__game__"):
    main()
