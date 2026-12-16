"""Quit one live debug game.

    python tools/scripting/close.py -s NAME

The first argument is the session when the command omits -s.
"""
import sys

import nsmbu

USAGE = "usage: python tools/scripting/close.py -s NAME"


def main(argv):
    if nsmbu.cli_session():
        if argv:
            raise SystemExit(USAGE)
        session = nsmbu.session()
    else:
        if len(argv) != 1:
            raise SystemExit(USAGE)
        session = nsmbu.session(argv[0])
    session.close()


if __name__ == "__main__":
    main(sys.argv[1:])
