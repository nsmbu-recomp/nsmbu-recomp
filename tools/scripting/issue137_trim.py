"""Reproduce the issue 137 texture corruption under forced memory trims.

    python tools/scripting/issue137_trim.py -s issue137

Sets NSMBU_TEST_TRIM=1 so every frame takes a full memory trim, then walks
the course -> map -> course transitions where textures idle out and are
restored. On a build with the eviction-restore bug the map and course
screenshots after the transitions show wrong or missing textures.
Screenshots land under NSMBU_ISSUE137_OUT with the NSMBU_ISSUE137_TAG prefix.
"""

import os
import time
from pathlib import Path

import nsmbu

os.environ["NSMBU_TEST_TRIM"] = "1"

session = nsmbu.session("issue137")
OUT = Path(os.environ.get("NSMBU_ISSUE137_OUT", "/tmp/nsmbu-recomp/issue137"))
TAG = os.environ.get("NSMBU_ISSUE137_TAG", "trim")


def course_up(status):
    live = session.exchange({"cmd": "status"})
    return bool(live.get("course")) and bool(live.get("area")) and status.pack == "1-1"


def standing(status):
    player = status.player
    return player is not None and abs(player["x"]) > 50 and player["y"] < -200


def map_up(status):
    live = session.exchange({"cmd": "status"})
    return not live.get("course") and status.scene in ("CourseSelect", "Map")


def shot(name):
    path = OUT / f"{TAG}-{name}.png"
    print(session.screenshot(str(path)), flush=True)
    print(session.status(), flush=True)
    print(session.exchange({"cmd": "status"}), flush=True)


def wait_course():
    session.watch(quiet=None)
    session.wait(course_up, timeout=180)
    session.wait(standing, timeout=90)
    time.sleep(10)


def wait_map():
    session.wait(map_up, timeout=180)
    time.sleep(5)


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    try:
        print(session.open("1-1"), flush=True)
    except nsmbu.GameError as err:
        if "already open" not in str(err):
            raise
        print(session.open(), flush=True)
    wait_course()
    shot("course-first")

    print(session.leave(), flush=True)
    wait_map()
    shot("map-after-course")

    print(session.goto("1-1"), flush=True)
    wait_course()
    shot("course-after-map")

    print(session.log(tag="vulkan", lines=60), flush=True)
    print(session.log(tag="boot", lines=5), flush=True)


if __name__ == "__main__":
    main()
