"""Open one debug game and wait until its scene matches.

    python tools/scripting/wait_scene.py -s NAME SCENE
    python tools/scripting/wait_scene.py -s NAME SCENE 1-1

SCENE is the status scene, such as Title, FileSelect, CourseSelect, Menu,
CourseTask, or Map. The backstop is 180 seconds. A frozen frame, or a screen that is not a boot or a course load, fails sooner. No course token attaches to a
game that is already listening, or boots to the title. A course token is a
launch argument and fails when that game is already open.
The first argument is the session when the command omits -s.
"""

import sys
import time

import nsmbu

TIMEOUT = 180


def wait_for(session, scene, timeout=TIMEOUT, pause=time.sleep, clock=None):
    try:
        return session.wait(
            lambda sample: sample.scene == scene,
            timeout=timeout,
            pause=pause,
            clock=clock,
        )
    except nsmbu.GameError as error:
        raise SystemExit(f"{error} (wanted {scene})")


USAGE = "usage: python tools/scripting/wait_scene.py -s NAME SCENE [COURSE]"


def main(argv):
    if nsmbu.cli_session():
        if len(argv) not in (1, 2) or not argv[0].strip():
            raise SystemExit(USAGE)
        session = nsmbu.session()
        if len(argv) == 2:
            session.open(argv[1])
        else:
            session.open()
        wait_for(session, argv[0])
        return
    if len(argv) not in (2, 3) or not argv[1].strip():
        raise SystemExit(USAGE)
    session = nsmbu.session(argv[0])
    if len(argv) == 3:
        session.open(argv[2])
    else:
        session.open()
    wait_for(session, argv[1])


if __name__ == "__main__":
    main(sys.argv[1:])
