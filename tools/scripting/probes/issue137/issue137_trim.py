"""Reproduce the issue 137 texture corruption under forced memory trims.

    nsmbu-agent py -s issue137 probes/issue137/issue137_trim.py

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

OUT = Path(os.environ.get("NSMBU_ISSUE137_OUT", "/tmp/nsmbu-recomp/issue137"))
TAG = os.environ.get("NSMBU_ISSUE137_TAG", "trim")


def course_up(status):
    live = nsmbu.exchange({"cmd": "status"})
    return bool(live.get("course")) and bool(live.get("area")) and status.pack == "1-1"


def standing(status):
    player = status.player
    return player is not None and abs(player["x"]) > 50 and player["y"] < -200


def map_up(status):
    live = nsmbu.exchange({"cmd": "status"})
    return not live.get("course") and status.scene in ("CourseSelect", "Map")


def shot(name):
    path = OUT / f"{TAG}-{name}.png"
    print(nsmbu.screenshot(str(path)), flush=True)
    print(nsmbu.status(), flush=True)
    print(nsmbu.exchange({"cmd": "status"}), flush=True)


def wait_course():
    nsmbu.watch(quiet=None)
    nsmbu.wait(course_up, timeout=180)
    nsmbu.wait(standing, timeout=90)
    time.sleep(10)


def wait_map():
    nsmbu.wait(map_up, timeout=180)
    time.sleep(5)

OUT.mkdir(parents=True, exist_ok=True)
try:
    print(nsmbu.open("1-1"), flush=True)
except nsmbu.GameError as err:
    if "already open" not in str(err):
        raise
    print(nsmbu.open(), flush=True)
wait_course()
shot("course-first")

print(nsmbu.leave(), flush=True)
wait_map()
shot("map-after-course")

print(nsmbu.goto("1-1"), flush=True)
wait_course()
shot("course-after-map")

print(nsmbu.log(tag="vulkan", lines=60), flush=True)
print(nsmbu.log(tag="boot", lines=5), flush=True)
