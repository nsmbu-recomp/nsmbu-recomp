"""Capture 1-1 overworld and later areas for issue 137.

    python tools/scripting/issue137_probe.py -s issue137

Opens Acorn Plains Way, waits until Mario is standing, then screenshots
the start, a noclip fly past the first pipes, and each extra course file.
Leaves the session open so a later run can attach with the same -s.
"""

import os
from pathlib import Path

import nsmbu

session = nsmbu.session("issue137")
OUT = Path(os.environ.get("NSMBU_ISSUE137_OUT", "/tmp/nsmbu-recomp/issue137"))
TAG = os.environ.get("NSMBU_ISSUE137_TAG", "default")


def course_up(status):
    live = session.exchange({"cmd": "status"})
    return bool(live.get("course")) and bool(live.get("area")) and status.pack == "1-1"


def standing(status):
    player = status.player
    return player is not None and abs(player["x"]) > 50 and player["y"] < -200


def shot(name):
    path = OUT / f"{TAG}-{name}.png"
    print(session.screenshot(str(path)), flush=True)
    print(session.status(), flush=True)
    print(session.exchange({"cmd": "status"}), flush=True)


def actors():
    text = session.actors(limit=48, radius=2000)
    print(text, flush=True)
    return text


def quiet_cheats():
    path = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / session.name / "settings.ini"
    if not path.is_file():
        return
    lines = []
    for line in path.read_text(encoding="utf-8").splitlines(True):
        key = line.split("=", 1)[0]
        if key in ("noclip", "superStar"):
            lines.append(f"{key}=0\n")
        else:
            lines.append(line)
    path.write_text("".join(lines), encoding="utf-8")


def wait_course():
    session.watch(quiet=None)
    session.wait(course_up, timeout=180)
    session.wait(standing, timeout=90)


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    quiet_cheats()
    try:
        print(session.open("1-1"), flush=True)
    except nsmbu.GameError as err:
        if "already open" not in str(err):
            raise
        print(session.open(), flush=True)
    wait_course()
    shot("start")
    actors()

    session.settings(cheatsEnabled=True, noclip=True, superStar=False, infiniteTime=True)
    session.stick(1, 0, frames=180)
    shot("fly-right")
    actors()
    session.stick(1, 0, frames=180)
    shot("fly-far")
    actors()

    for area in (2, 3, 4):
        try:
            print(session.goto("1-1", area=area, entrance=0), flush=True)
            wait_course()
            shot(f"area{area}")
            actors()
        except nsmbu.GameError as err:
            print(f"area {area} failed: {err}", flush=True)

    print(session.log(tag="gfx", lines=40), flush=True)
    print(session.log(tag="boot", lines=5), flush=True)


if __name__ == "__main__":
    main()
