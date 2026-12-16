#!/usr/bin/env python3
"""Measure the 1-1 ground step at 120 fps from the course replay.

The script plays tools/replay/1-1.replay. It captures six TV frames after
player x passes 1500, then prints the yellow ? block's min-x deltas.

class: sample      about 4 px on each present
class: logic-step  about 8 px (one logic step)
class: split       about 32 px (blend box and logic step disagree)
"""
import argparse
import os
import subprocess
import sys
import tempfile

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
REPLAY = os.path.join(ROOT, "tools", "replay", "1-1.replay")
FRAME_COUNT = 6

GAME_SCRIPT = """
import os
import time
import nsmbu

session = nsmbu.session(os.environ["GROUND_SHIFT_SESSION"])
paths = os.environ["GROUND_SHIFT_FRAMES"].split("|")
session.open("1-1")
try:
    seen = None
    hit = None
    for _ in range(160):
        st = session.status()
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
"""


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


def capture(session):
    paths = frame_paths()
    env = os.environ.copy()
    env["NSMBU_REPLAY_INPUT"] = REPLAY
    env["NSMBU_INTERP_FPS"] = "120"
    env["NSMBU_UNCAPPED"] = "0"
    env["GROUND_SHIFT_FRAMES"] = "|".join(paths)
    env["GROUND_SHIFT_SESSION"] = session
    scripting = os.path.join(ROOT, "tools", "scripting")
    env["PYTHONPATH"] = scripting + (os.pathsep + env["PYTHONPATH"] if env.get("PYTHONPATH") else "")
    completed = subprocess.run(
        [sys.executable, "-"],
        input=GAME_SCRIPT,
        text=True,
        env=env,
        cwd=ROOT,
    )
    if completed.returncode != 0:
        return completed.returncode
    return report(paths)


def main(argv=None):
    parser = argparse.ArgumentParser(description="Measure the 1-1 ground step at 120 fps.")
    parser.add_argument("--measure", nargs="+", metavar="PNG", help="measure these frames and skip the game")
    parser.add_argument("--session", default="ground")
    args = parser.parse_args(argv)
    if args.measure:
        return report(args.measure)
    if not os.path.isfile(REPLAY):
        print(f"missing replay file {REPLAY}", file=sys.stderr)
        return 1
    return capture(args.session)


if __name__ == "__main__":
    sys.exit(main())
