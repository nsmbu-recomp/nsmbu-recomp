"""Open the bound debug game and print status.

    nsmbu-agent py -s NAME checks/status.py
    nsmbu-agent py -s NAME checks/status.py -- 1-1

No course token attaches to a game that is already listening, or boots to the title.
A course token is a launch argument. It fails when that game is already open.
"""
import sys

import nsmbu

args = sys.argv[1:]
if len(args) > 1:
    raise SystemExit("usage: status.py [COURSE]")
if args:
    nsmbu.open(args[0])
else:
    nsmbu.open()
print(nsmbu.status())
