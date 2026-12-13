"""Quit one live debug game.

    python tools/scripting/close.py NAME
"""
import sys

import nsmbu


def main(argv):
    if len(argv) != 1:
        raise SystemExit("usage: python tools/scripting/close.py NAME")
    nsmbu.session(argv[0])
    nsmbu.close()


if __name__ == "__main__":
    main(sys.argv[1:])
