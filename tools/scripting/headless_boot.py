"""One hidden exit-at-frame boot (NSMBU_PRESS timelines, frame dumps).

Set NSMBU_EXIT_AT_FRAME in the environment before you run this script.

    NSMBU_EXIT_AT_FRAME=7100 python3 tools/scripting/headless_boot.py w11
    NSMBU_EXIT_AT_FRAME=7100 python3 tools/scripting/headless_boot.py survey -- 1-1
"""
import sys

import nsmbu


def main(argv):
    if not argv:
        return nsmbu.scripted_boot()
    name = argv[0]
    launch = argv[1:]
    if launch and launch[0] == "--":
        launch = launch[1:]
    return nsmbu.scripted_boot(name, *launch)


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))