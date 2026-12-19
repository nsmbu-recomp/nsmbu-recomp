"""Probe #77: walk into the area-3 finale scroll line and wait for the intro.

    nsmbu-agent py -s bowser77 probes/bowser/bowser_cutscene_probe.py

Opens 8-43 area 3 entrance 11, walks right past the Ready scroll line (~2256),
releases the stick, and waits so the Forcedemo walk can show. Screenshots and
[demo] log lines go under .tmp/game-verify/<session>/.
"""

from pathlib import Path

import nsmbu

PACK = "8-43"
AREA = 3
ENTRANCE = 11
# Ready gate: player X >= mDemoScrollX - 48 (~2256 when scrollX is ~2304).
CROSS_X = 2300.0


def out_dir():
    path = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / nsmbu.name()
    path.mkdir(parents=True, exist_ok=True)
    return path


def player_xy(status):
    player = status.player or {}
    return float(player.get("x", 0)), float(player.get("y", 0))


def hold_stick(x, y, frames):
    nsmbu.stick(x, y, frames=frames)
    return nsmbu.wait_step(frames)


def shot(name):
    path = out_dir() / name
    written = nsmbu.screenshot(str(path))
    print(f"shot {written}", flush=True)
    return written


try:
    folder = out_dir()
    for child in folder.iterdir():
        if child.is_file():
            child.unlink()
    print(f"session={nsmbu.name()} out={folder}", flush=True)

    nsmbu.clear_boot_cheats()
    print(nsmbu.open(PACK, area=AREA, entrance=ENTRANCE), flush=True)
    last = nsmbu.wait_course(pack=PACK, timeout=120)
    print(f"course visible {last}", flush=True)

    nsmbu.settings(cheatsEnabled=True, infiniteTime=True, superStar=False, noclip=False)
    shot("probe-start.png")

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

    start_x = x
    moved = yanked
    for t in range(25):
        nsmbu.wait_frames(12)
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
        raise SystemExit(0)
    print("RESULT no-demo-walk", flush=True)
    raise SystemExit(2)
finally:
    try:
        nsmbu.close()
    except nsmbu.GameError as error:
        print(f"close: {error}", flush=True)