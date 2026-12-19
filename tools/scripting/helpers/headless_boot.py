"""One hidden exit-at-frame boot (NSMBU_PRESS timelines, frame dumps).

Set NSMBU_EXIT_AT_FRAME in the environment before you run this script.

    NSMBU_EXIT_AT_FRAME=7100 python3 tools/scripting/helpers/headless_boot.py w11
    NSMBU_EXIT_AT_FRAME=7100 python3 tools/scripting/helpers/headless_boot.py survey -- 1-1
"""
import os
import sys

CLI_DIR = os.path.join(
    os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))),
    "cli",
)
if CLI_DIR not in sys.path:
    sys.path.insert(0, CLI_DIR)

import nsmbu

args = sys.argv[1:]
if not args:
    raise SystemExit(nsmbu.scripted_boot())
name = args[0]
launch = args[1:]
if launch and launch[0] == "--":
    launch = launch[1:]
raise SystemExit(nsmbu.scripted_boot(name, *launch))
