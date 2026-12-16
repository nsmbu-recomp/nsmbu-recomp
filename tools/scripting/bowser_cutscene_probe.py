"""Probe #77: walk into the area-3 finale scroll line and wait for the intro.

    python tools/scripting/bowser_cutscene_probe.py -s bowser77

Opens 8-43 area 3 entrance 11, walks right past the Ready scroll line (~2256),
releases the stick, and waits so the Forcedemo walk can show. Screenshots and
[demo] log lines go under .tmp/game-verify/<session>/.
"""

import sys
import time
from pathlib import Path

import nsmbu

PACK = "8-43"
AREA = 3
ENTRANCE = 11
# Ready gate: player X >= mDemoScrollX - 48 (~2256 when scrollX is ~2304).
CROSS_X = 2300.0


def out_dir():
    path = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / nsmbu.session_name()
    path.mkdir(parents=True, exist_ok=True)
    return path


def player_xy(status):
    player = status.player or {}
    return float(player.get("x", 0)), float(player.get("y", 0))


def full_status():
    return nsmbu.exchange({"cmd": "status"})


def course_visible(status, full):
    return status.pack == PACK and bool(full.get("area")) and bool(full.get("course"))


def hold_stick(x, y, frames):
    before = float(nsmbu.status().step)
    nsmbu.stick(x, y, frames=frames)
    deadline = time.monotonic() + max(8.0, frames / 30.0)
    target = before + frames
    last = None
    while True:
        last = nsmbu.status()
        if float(last.step) >= target - 1:
            return last
        if time.monotonic() >= deadline:
            return last
        time.sleep(0.05)


def shot(name):
    path = out_dir() / name
    written = nsmbu.screenshot(str(path))
    print(f"shot {written}", flush=True)
    return written


def main(argv):
    if argv:
        raise SystemExit("usage: python tools/scripting/bowser_cutscene_probe.py -s NAME")
    if not nsmbu.cli_session():
        nsmbu.session("bowser77")
    folder = out_dir()
    for child in folder.iterdir():
        if child.is_file():
            child.unlink()
    print(f"session={nsmbu.session_name()} out={folder}", flush=True)

    settings = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / nsmbu.session_name() / "settings.ini"
    if settings.is_file():
        text = settings.read_text()
        for key in ("noclip=1", "superStar=1"):
            text = text.replace(key, key[:-1] + "0")
        settings.write_text(text)

    print(nsmbu.open(PACK, area=AREA, entrance=ENTRANCE), flush=True)
    deadline = time.monotonic() + 120
    while time.monotonic() < deadline:
        last = nsmbu.status()
        full = full_status()
        nsmbu.pulse(last)
        if course_visible(last, full):
            x, y = player_xy(last)
            if abs(x) > 50 and y < -200:
                print(f"course visible {last}", flush=True)
                break
        time.sleep(0.4)
    else:
        raise SystemExit("timeout waiting for arena")

    nsmbu.settings(cheatsEnabled=True, infiniteTime=True, superStar=False, noclip=False)
    shot("probe-start.png")

    # BattleStDemo often yanks Mario while the stick is still held (stall near the
    # scroll line, then a large X jump). Detect that during the approach, not only
    # during the neutral wait afterward.
    stalled_x = None
    yanked = False
    for i in range(40):
        x, y = player_xy(nsmbu.status())
        print(f"walk i={i} x={x:.0f} y={y:.0f}", flush=True)
        if stalled_x is not None and x - stalled_x > 200:
            yanked = True
            print(f"demo yank from {stalled_x:.0f} to {x:.0f}", flush=True)
        if x >= CROSS_X:
            break
        before = x
        hold_stick(1.0, 0.0, 40)
        after, _ = player_xy(nsmbu.status())
        if before >= 1850 and abs(after - before) < 8:
            stalled_x = after
    hold_stick(0, 0, 10)
    shot("probe-crossed.png")
    x, y = player_xy(nsmbu.status())
    print(f"crossed x={x:.0f} y={y:.0f}; waiting for demo walk", flush=True)

    # Neutral stick: catch a late setControlDemoWalk if the yank was missed above.
    start_x = x
    moved = yanked
    for t in range(25):
        time.sleep(0.4)
        st = nsmbu.status()
        x, y = player_xy(st)
        dx = x - start_x
        print(f"wait t={t} {st} dx={dx:.0f}", flush=True)
        if abs(dx) > 40:
            moved = True
            shot("probe-demo.png")
            break
        if t in (5, 12, 20):
            shot(f"probe-wait-{t}.png")

    if moved and yanked:
        shot("probe-demo.png")
    print(nsmbu.log(tag="demo", lines=40), flush=True)
    if moved:
        print("RESULT demo-walk", flush=True)
        return 0
    print("RESULT no-demo-walk", flush=True)
    return 2


if __name__ == "__main__":
    code = 1
    try:
        code = main(sys.argv[1:])
    finally:
        try:
            nsmbu.close()
        except nsmbu.GameError as error:
            print(f"close: {error}", flush=True)
    raise SystemExit(code)
