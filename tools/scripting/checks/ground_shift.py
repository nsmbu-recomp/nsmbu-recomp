"""Measure the 1-1 ground step at 120 fps from the course replay.

    nsmbu-agent py -s ground checks/ground_shift.py

Plays the checked-in 1-1 pad timeline. Captures six TV frames after
player x passes 1500, then prints the yellow ? block's min-x deltas.

class: sample      about 4 px on each present
class: logic-step  about 8 px (one logic step)
class: split       about 32 px (blend box and logic step disagree)
"""

import argparse
import os
import sys
import tempfile
import time

_CHECK_DIR = os.path.dirname(os.path.abspath(__file__))
_SCRIPTING = os.path.dirname(_CHECK_DIR)
_CLI = os.path.join(os.path.dirname(_SCRIPTING), "cli")
for folder in (_CHECK_DIR, _SCRIPTING, _CLI):
    if folder not in sys.path:
        sys.path.insert(0, folder)

from _ground_shift import report

FRAME_COUNT = 6

parser = argparse.ArgumentParser(
    description="Measure the 1-1 ground step at 120 fps."
)
parser.add_argument(
    "--measure",
    nargs="+",
    metavar="PNG",
    help="measure these frames and skip the game",
)
args = parser.parse_args()
if args.measure:
    raise SystemExit(report(args.measure))

import nsmbu
import replays


def frame_paths():
    directory = os.path.join(tempfile.gettempdir(), "nsmbu-recomp", "ground-shift")
    os.makedirs(directory, exist_ok=True)
    return [os.path.join(directory, f"p{index}.png") for index in range(FRAME_COUNT)]


def capture(paths):
    os.environ["NSMBU_REPLAY_INPUT"] = replays.materialize(replays.load("1-1"))
    os.environ["NSMBU_INTERP_FPS"] = "120"
    os.environ["NSMBU_UNCAPPED"] = "0"
    nsmbu.open("1-1")
    try:
        nsmbu.fail_when(nsmbu.left_course, "mario died")
        nsmbu.fail_when(nsmbu.left_pack("1-1"), "left 1-1")
        nsmbu.watch(quiet=5)
        seen = None
        hit = None
        deadline = time.monotonic() + 90
        while time.monotonic() < deadline:
            st = nsmbu.status()
            nsmbu.pulse(st)
            player = st.player
            if player and st.pack == "1-1":
                x = player.get("x") or 0
                if seen is not None and x > 1500 and x > seen + 4:
                    hit = st
                    print("HIT", st, flush=True)
                    break
                seen = x
            time.sleep(0.15)
        if hit is None:
            raise SystemExit("camera not scrolling")
        print(nsmbu.picture(*paths), flush=True)
    finally:
        nsmbu.close()


paths = frame_paths()
capture(paths)
raise SystemExit(report(paths))