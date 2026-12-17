#!/usr/bin/env python3
"""Measure the 1-1 ground step at 120 fps from the course replay.

    python tools/scripting/ground_shift.py -s ground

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

from PIL import Image

import nsmbu
import replays

session = nsmbu.session("ground")

FRAME_COUNT = 6


def yellow_min_x(image):
    """Left edge of the yellow ? block, or None when that block is absent."""
    pixels = image.convert("RGB").load()
    width, height = image.size
    xs = []
    y1 = min(430, height)
    x1 = min(1200, width)
    for y in range(min(300, y1), y1):
        for x in range(min(400, x1), x1):
            red, green, blue = pixels[x, y]
            if red > 220 and 170 < green < 230 and blue < 60:
                xs.append(x)
    if not xs:
        return None
    return min(xs)


def classify(deltas):
    """Name the ground step. One leading zero is a repeated present."""
    if not deltas:
        return "unknown"
    body = [abs(delta) for delta in deltas]
    if any(delta >= 24 for delta in body):
        return "split"
    nonzero = [delta for delta in body if delta != 0]
    if not nonzero or body.count(0) > 1:
        return "unknown"
    if all(2 <= delta <= 6 for delta in nonzero):
        return "sample"
    if all(7 <= delta <= 12 for delta in nonzero):
        return "logic-step"
    return "unknown"


def report(paths):
    mins = [yellow_min_x(Image.open(path)) for path in paths]
    print("frames:", " ".join(paths))
    if any(value is None for value in mins):
        print("yellow-min-x: missing")
        return 1
    deltas = [mins[i + 1] - mins[i] for i in range(len(mins) - 1)]
    print("yellow-min-x:", " ".join(str(value) for value in mins))
    print("deltas:", " ".join(str(delta) for delta in deltas))
    print("class:", classify(deltas))
    return 0


def frame_paths():
    directory = os.path.join(tempfile.gettempdir(), "nsmbu-recomp", "ground-shift")
    os.makedirs(directory, exist_ok=True)
    return [os.path.join(directory, f"p{index}.png") for index in range(FRAME_COUNT)]


def capture(paths):
    os.environ["NSMBU_REPLAY_INPUT"] = replays.materialize(replays.load("1-1"))
    os.environ["NSMBU_INTERP_FPS"] = "120"
    os.environ["NSMBU_UNCAPPED"] = "0"
    session.open("1-1")
    try:
        session.fail_when(nsmbu.left_course, "mario died")
        session.fail_when(nsmbu.left_pack("1-1"), "left 1-1")
        session.watch(quiet=5)
        seen = None
        hit = None
        deadline = time.monotonic() + 90
        while time.monotonic() < deadline:
            st = session.status()
            session.pulse(st)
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
        print(session.picture(*paths), flush=True)
    finally:
        session.close()


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="Measure the 1-1 ground step at 120 fps."
    )
    parser.add_argument(
        "--measure",
        nargs="+",
        metavar="PNG",
        help="measure these frames and skip the game",
    )
    args = parser.parse_args(argv)
    if args.measure:
        return report(args.measure)
    paths = frame_paths()
    capture(paths)
    return report(paths)


if __name__ == "__main__":
    sys.exit(main())
