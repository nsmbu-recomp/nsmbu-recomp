"""Open the bound debug game and wait until its scene matches.

    nsmbu-agent py -s NAME checks/wait_scene.py -- SCENE
    nsmbu-agent py -s NAME checks/wait_scene.py -- SCENE 1-1

SCENE is the status scene, such as Title, FileSelect, CourseSelect, Menu,
CourseTask, or Map. The backstop is 180 seconds.
"""
import sys

import nsmbu

TIMEOUT = 180
args = sys.argv[1:]
if len(args) not in (1, 2) or not args[0].strip():
    raise SystemExit("usage: wait_scene.py SCENE [COURSE]")
if len(args) == 2:
    nsmbu.open(args[1])
else:
    nsmbu.open()
try:
    nsmbu.wait(lambda sample: sample.scene == args[0], timeout=TIMEOUT)
except nsmbu.GameError as error:
    raise SystemExit(f"{error} (wanted {args[0]})")
