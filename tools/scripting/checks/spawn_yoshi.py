"""Check the Spawn Yoshi cheat button.

    nsmbu-agent py -s yoshi checks/spawn_yoshi.py -- 1-1

Opens a course, drives Settings > Cheats through the scripting overlay API,
clicks "Yoshi by player 1", then prints the actors around the player.
"""

import sys
import time

import nsmbu

USAGE = "usage: nsmbu-agent py -s NAME checks/spawn_yoshi.py -- [COURSE]"
YOSHI_PROFILE = 442


def wait_course(timeout=180):
    try:
        return nsmbu.wait(
            lambda last: last.course and last.scene in ("Map", "CourseTask") and last.player is not None,
            timeout=timeout,
        )
    except nsmbu.GameError as error:
        raise SystemExit(f"timeout waiting for a course: {error}")


def wait_control(name, timeout=10):
    deadline = time.monotonic() + timeout
    while True:
        state = nsmbu.overlay()
        item = state.find(name)
        if item is not None:
            return state, item
        if time.monotonic() >= deadline:
            raise SystemExit(f"timeout waiting for overlay control {name!r}, last={state}")
        time.sleep(0.1)


def wait_yoshi(timeout=10):
    deadline = time.monotonic() + timeout
    text = ""
    while True:
        text = nsmbu.actors(limit=64, radius=3000)
        if f"profile={YOSHI_PROFILE} " in text:
            return text
        if time.monotonic() >= deadline:
            log = nsmbu.log(tag="cheats", lines=20)
            if "resources are not loaded" in log:
                raise SystemExit(
                    "the game did not spawn a Yoshi: this course has no Yoshi "
                    "resources in memory, so the cheat skipped it\n" + log
                )
            raise SystemExit(f"timeout waiting for Yoshi, actors={text}")
        time.sleep(0.25)

course = sys.argv[1] if sys.argv[1:] else "1-1"
if len(sys.argv[1:]) > 1:
    raise SystemExit(USAGE)
nsmbu.open(course)
print(wait_course())

nsmbu.overlay_open("cheats")
_, enable = wait_control("Enable cheats")
if enable.get("checked") != 1:
    nsmbu.overlay_click("Enable cheats")
    deadline = time.monotonic() + 5
    while time.monotonic() < deadline:
        if nsmbu.overlay().find("Enable cheats").get("checked") == 1:
            break
        time.sleep(0.1)

nsmbu.overlay_click("Yoshi by player 1")
print(wait_yoshi())
print(nsmbu.screenshot())
