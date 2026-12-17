"""Attach to the issue 137 probe and capture play after the course card.

    python tools/scripting/issue137_continue.py -s issue137
"""

import os
import time
from pathlib import Path

import nsmbu

session = nsmbu.session("issue137")
OUT = Path(os.environ.get("NSMBU_ISSUE137_OUT", "/tmp/nsmbu-recomp/issue137"))
TAG = os.environ.get("NSMBU_ISSUE137_TAG", "default")


def shot(name):
    path = OUT / f"{TAG}-{name}.png"
    print(session.screenshot(str(path)), flush=True)
    print(session.status(), flush=True)
    print(session.exchange({"cmd": "status"}), flush=True)


def wait_play(timeout=90):
    session.watch(quiet=None)
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        status = session.status()
        full = session.exchange({"cmd": "status"})
        session.pulse(status)
        print(status, "scene", full.get("scene"), "file", full.get("course_file"), flush=True)
        if status.scene == "CourseTask" and full.get("area") and status.player:
            return
        time.sleep(0.5)
    raise nsmbu.GameError("course play did not start")


def goto_retry(area):
    deadline = time.monotonic() + 60
    while True:
        try:
            print(session.goto("1-1", area=area, entrance=0), flush=True)
            return
        except nsmbu.GameError as err:
            if not str(err).startswith("scene busy") or time.monotonic() >= deadline:
                raise
            time.sleep(0.25)


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    print(session.open(), flush=True)
    wait_play()
    time.sleep(1)
    shot("play")
    print(session.actors(limit=64, radius=4000), flush=True)

    session.settings(cheatsEnabled=True, noclip=True, superStar=False, infiniteTime=True)
    session.stick(1, 0, frames=240)
    time.sleep(0.5)
    shot("after-fly")
    print(session.actors(limit=64, radius=4000), flush=True)

    for area in (2, 3, 4):
        try:
            goto_retry(area)
            wait_play()
            time.sleep(1)
            shot(f"area{area}")
            print(session.actors(limit=64, radius=4000), flush=True)
        except nsmbu.GameError as err:
            print(f"area {area} failed: {err}", flush=True)

    print(session.log(tag="gfx", lines=30), flush=True)


if __name__ == "__main__":
    main()
