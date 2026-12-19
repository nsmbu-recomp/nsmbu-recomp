"""Attach to the issue 137 probe and capture play after the course card.

    nsmbu-agent py -s issue137 probes/issue137/issue137_continue.py
"""

import os
import time
from pathlib import Path

import nsmbu

OUT = Path(os.environ.get("NSMBU_ISSUE137_OUT", "/tmp/nsmbu-recomp/issue137"))
TAG = os.environ.get("NSMBU_ISSUE137_TAG", "default")


def shot(name):
    path = OUT / f"{TAG}-{name}.png"
    print(nsmbu.screenshot(str(path)), flush=True)
    print(nsmbu.status(), flush=True)
    print(nsmbu.exchange({"cmd": "status"}), flush=True)


def wait_play(timeout=90):
    nsmbu.watch(quiet=None)
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        status = nsmbu.status()
        full = nsmbu.exchange({"cmd": "status"})
        nsmbu.pulse(status)
        print(status, "scene", full.get("scene"), "file", full.get("course_file"), flush=True)
        if status.scene == "CourseTask" and full.get("area") and status.player:
            return
        time.sleep(0.5)
    raise nsmbu.GameError("course play did not start")


def goto_retry(area):
    deadline = time.monotonic() + 60
    while True:
        try:
            print(nsmbu.goto("1-1", area=area, entrance=0), flush=True)
            return
        except nsmbu.GameError as err:
            if not str(err).startswith("scene busy") or time.monotonic() >= deadline:
                raise
            time.sleep(0.25)

OUT.mkdir(parents=True, exist_ok=True)
print(nsmbu.open(), flush=True)
wait_play()
time.sleep(1)
shot("play")
print(nsmbu.actors(limit=64, radius=4000), flush=True)

nsmbu.settings(cheatsEnabled=True, noclip=True, superStar=False, infiniteTime=True)
nsmbu.stick(1, 0, frames=240)
time.sleep(0.5)
shot("after-fly")
print(nsmbu.actors(limit=64, radius=4000), flush=True)

for area in (2, 3, 4):
    try:
        goto_retry(area)
        wait_play()
        time.sleep(1)
        shot(f"area{area}")
        print(nsmbu.actors(limit=64, radius=4000), flush=True)
    except nsmbu.GameError as err:
        print(f"area {area} failed: {err}", flush=True)

print(nsmbu.log(tag="gfx", lines=30), flush=True)
