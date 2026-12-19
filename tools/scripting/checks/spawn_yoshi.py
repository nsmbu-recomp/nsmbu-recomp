"""Check the Spawn Yoshi cheat button.

    nsmbu-agent py -s yoshi checks/spawn_yoshi.py -- 1-1

Opens a course, drives Settings > Cheats through the scripting overlay API,
clicks "Yoshi by player 1", then prints the actors around the player.
"""

import sys

import nsmbu

USAGE = "usage: nsmbu-agent py -s NAME checks/spawn_yoshi.py -- [COURSE]"
YOSHI_PROFILE = 442


def wait_yoshi(timeout=10):
    try:
        nsmbu.wait(
            lambda _status: nsmbu.find_profile(YOSHI_PROFILE, limit=64, radius=3000)
            is not None,
            timeout=timeout,
            quiet=None,
            progress=lambda _status: nsmbu.find_profile(
                YOSHI_PROFILE, limit=64, radius=3000
            ),
        )
        return nsmbu.find_profile(YOSHI_PROFILE, limit=64, radius=3000)
    except nsmbu.GameError as error:
        text = nsmbu.actors(limit=64, radius=3000)
        log = nsmbu.log(tag="cheats", lines=20)
        if "resources are not loaded" in log:
            raise SystemExit(
                "the game did not spawn a Yoshi: this course has no Yoshi "
                "resources in memory, so the cheat skipped it\n" + log
            )
        raise SystemExit(f"timeout waiting for Yoshi, actors={text}: {error}")


course = sys.argv[1] if sys.argv[1:] else "1-1"
if len(sys.argv[1:]) > 1:
    raise SystemExit(USAGE)
nsmbu.open(course)
print(nsmbu.wait_course(pack=course))

nsmbu.overlay_open("cheats")
nsmbu.wait_overlay("Enable cheats")
enable = nsmbu.overlay().find("Enable cheats")
if enable.get("checked") != 1:
    nsmbu.overlay_click("Enable cheats")
    nsmbu.wait_overlay("Enable cheats", checked=1, timeout=5)

nsmbu.overlay_click("Yoshi by player 1")
print(wait_yoshi())
print(nsmbu.screenshot())
