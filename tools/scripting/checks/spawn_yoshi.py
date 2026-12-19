"""Check the Spawn Yoshi cheat button.

    nsmbu-agent py -s yoshi checks/spawn_yoshi.py -- 1-1

Opens a course, drives Settings > Cheats through the scripting overlay API,
clicks "Yoshi by player 1", then prints the actors around the player.
"""

import sys

import nsmbu

USAGE = "usage: nsmbu-agent py -s NAME checks/spawn_yoshi.py -- [COURSE]"
YOSHI_PROFILE = 442


class ActorSample:
    """Status timers plus the actors text for the Yoshi wait."""

    def __init__(self, status, text):
        self.frame = status.frame
        self.step = status.step
        self.scene = status.scene
        self.pack = status.pack
        self.entering = status.entering
        self.course = status.course
        self.map = status.map
        self.player = status.player
        self.text = text

    def __str__(self):
        return self.text


def wait_yoshi(timeout=10):
    def read():
        return ActorSample(nsmbu.status(), nsmbu.actors(limit=64, radius=3000))

    try:
        sample = nsmbu.wait(
            lambda row: f"profile={YOSHI_PROFILE} " in row.text,
            timeout=timeout,
            quiet=None,
            read=read,
            progress=lambda row: row.text,
        )
        return sample.text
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
