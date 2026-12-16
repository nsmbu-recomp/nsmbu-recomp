"""Open one debug game and print status.

    python tools/scripting/status.py -s NAME
    python tools/scripting/status.py -s NAME 1-1

No course token attaches to a game that is already listening, or boots to the title.
A course token is a launch argument. It fails when that game is already open.
The first argument is the session when the command omits -s.
"""

import sys

import nsmbu

USAGE = "usage: python tools/scripting/status.py -s NAME [COURSE]"


def main(argv):
    if nsmbu.cli_session():
        if len(argv) > 1:
            raise SystemExit(USAGE)
        session = nsmbu.session()
        if argv:
            session.open(argv[0])
        else:
            session.open()
    else:
        if len(argv) not in (1, 2):
            raise SystemExit(USAGE)
        session = nsmbu.session(argv[0])
        if len(argv) == 2:
            session.open(argv[1])
        else:
            session.open()
    print(session.status())


if __name__ == "__main__":
    main(sys.argv[1:])
