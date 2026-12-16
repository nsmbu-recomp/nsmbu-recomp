"""Check the Spawn Yoshi cheat button.

    python tools/scripting/spawn_yoshi.py -s yoshi 1-1

Opens a course, drives Settings > Cheats through the scripting overlay API,
clicks "Yoshi by player 1", then prints the actors around the player.
"""

import sys
import time

import nsmbu

USAGE = "usage: python tools/scripting/spawn_yoshi.py -s NAME [COURSE]"
YOSHI_PROFILE = 442


def wait_course(session, timeout=180):
    try:
        return session.wait(
            lambda last: last.course and last.scene in ("Map", "CourseTask") and last.player is not None,
            timeout=timeout,
        )
    except nsmbu.GameError as error:
        raise SystemExit(f"timeout waiting for a course: {error}")


def wait_control(session, name, timeout=10):
    deadline = time.monotonic() + timeout
    while True:
        state = session.overlay()
        item = state.find(name)
        if item is not None:
            return state, item
        if time.monotonic() >= deadline:
            raise SystemExit(f"timeout waiting for overlay control {name!r}, last={state}")
        time.sleep(0.1)


def wait_yoshi(session, timeout=10):
    deadline = time.monotonic() + timeout
    text = ""
    while True:
        text = session.actors(limit=64, radius=3000)
        if f"profile={YOSHI_PROFILE} " in text:
            return text
        if time.monotonic() >= deadline:
            log = session.log(tag="cheats", lines=20)
            if "resources are not loaded" in log:
                raise SystemExit(
                    "the game did not spawn a Yoshi: this course has no Yoshi "
                    "resources in memory, so the cheat skipped it\n" + log
                )
            raise SystemExit(f"timeout waiting for Yoshi, actors={text}")
        time.sleep(0.25)


def main(argv):
    if nsmbu.cli_session():
        course = argv[0] if argv else "1-1"
        if len(argv) > 1:
            raise SystemExit(USAGE)
        session = nsmbu.session()
        session.open(course)
    else:
        if len(argv) not in (1, 2):
            raise SystemExit(USAGE)
        session = nsmbu.session(argv[0])
        session.open(argv[1] if len(argv) == 2 else "1-1")
    print(wait_course(session))

    session.overlay_open("cheats")
    _, enable = wait_control(session, "Enable cheats")
    if enable.get("checked") != 1:
        session.overlay_click("Enable cheats")
        deadline = time.monotonic() + 5
        while time.monotonic() < deadline:
            if session.overlay().find("Enable cheats").get("checked") == 1:
                break
            time.sleep(0.1)

    session.overlay_click("Yoshi by player 1")
    print(wait_yoshi(session))
    print(session.screenshot())


if __name__ == "__main__":
    main(sys.argv[1:])
