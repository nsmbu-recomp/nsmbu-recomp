"""Open one debug game and wait until its scene matches.

    python tools/scripting/wait_scene.py -s NAME SCENE
    python tools/scripting/wait_scene.py -s NAME SCENE 1-1

SCENE is the status scene, such as Title, FileSelect, CourseSelect, Menu,
CourseTask, or Map. The wait is 180 seconds. No course token attaches to a
game that is already listening, or boots to the title. A course token is a
launch argument and fails when that game is already open.
The first argument is the session when the command omits -s.
"""

import sys
import time

import nsmbu

TIMEOUT = 180


def wait_for(scene, timeout=TIMEOUT, pause=time.sleep):
    deadline = time.monotonic() + timeout
    last = None
    while True:
        last = nsmbu.status()
        if last.scene == scene:
            print(last)
            return last
        if time.monotonic() >= deadline:
            print(last)
            raise SystemExit(f"timeout waiting for scene {scene}")
        pause(0.25)


USAGE = "usage: python tools/scripting/wait_scene.py -s NAME SCENE [COURSE]"


def main(argv):
    if nsmbu.cli_session():
        if len(argv) not in (1, 2) or not argv[0].strip():
            raise SystemExit(USAGE)
        if len(argv) == 2:
            nsmbu.open(argv[1])
        else:
            nsmbu.open()
        wait_for(argv[0])
        return
    if len(argv) not in (2, 3) or not argv[1].strip():
        raise SystemExit(USAGE)
    nsmbu.session(argv[0])
    if len(argv) == 3:
        nsmbu.open(argv[2])
    else:
        nsmbu.open()
    wait_for(argv[1])


if __name__ == "__main__":
    main(sys.argv[1:])
