"""Issue 77: final Bowser fight in 8-43 area 3 (and bridge when needed).

    nsmbu-agent py -s bowser77 probes/bowser/bowser_bridge.py

Opens The Final Battle straight into area 3 (course3.bin, checkpoint
entrance 11) so the arena fight loads without beating bridge Bowser.
Entrance 7 is FinalBoss create and leaves Mario invisible on a directed
open. Area 3 places FinalKoopa (profile 374) and FinalKoopaJr (725).
Screenshots land in .tmp/game-verify/<session>/. Exit 0 when 374 or 725
is in the actor list. Exit 2 when the arena never loads them.
"""

import sys
from pathlib import Path

import nsmbu

USAGE = "usage: nsmbu-agent py -s NAME probes/bowser/bowser_bridge.py"

PACK = "8-43"
# Area 3 = course3.bin. Entrance 11 (checkpoint) uses normal player create so
# Mario draws. Entrance 7 is FinalBoss: retail initialFinalBoss is empty, and a
# directed open never leaves DemoCreate, so the player stays invisible.
AREA = 3
ENTRANCE = 11
FINAL_KOOPA = 374
FINAL_JR = 725
WATCH = (714, 715, 689, 690, 374, 725, 691, 716, 265)


def out_dir():
    path = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / nsmbu.name()
    path.mkdir(parents=True, exist_ok=True)
    return path


def player_xy(status):
    player = status.player or {}
    return float(player.get("x", 0)), float(player.get("y", 0))


def place_line(status):
    return (
        f"area={status.area} course={status.course} map={status.map} "
        f"node={status.node_name} lock={status.map_lock}"
    )


def hold_stick(x, y, frames):
    nsmbu.stick(x, y, frames=frames)
    return nsmbu.wait_step(frames)


def watch_line(rows):
    found = []
    for row in rows:
        profile = int(row["profile"])
        if profile in WATCH:
            found.append(f"{profile}@({row['x']:.0f},{row['y']:.0f})")
    return " ".join(found) if found else "-"


def prep_cheats():
    """Infinite time on, Super Star and Noclip off. No overlay flash."""
    nsmbu.settings(
        cheatsEnabled=True,
        infiniteTime=True,
        superStar=False,
        noclip=False,
    )


def shot(name):
    path = out_dir() / name
    written = nsmbu.screenshot(str(path))
    print(f"shot {written}", flush=True)
    return written


def dump_actors(name, rows):
    path = out_dir() / name
    lines = [
        f"profile={int(row['profile'])} x={row['x']:.1f} y={row['y']:.1f} "
        f"vx={row.get('vx', 0):.2f} vy={row.get('vy', 0):.2f}"
        for row in rows
    ]
    path.write_text("\n".join(lines) + ("\n" if lines else ""))
    print(f"actors {path} {watch_line(rows)}", flush=True)
    return path


def still_in_course():
    status = nsmbu.status()
    if status.scene == "CourseSelect" or not status.area:
        print(f"left course {status} {place_line(status)}", flush=True)
        return False
    return True


def walk_right(steps=24, frames=40):
    """Hold right on the floor. No Noclip."""
    for i in range(steps):
        if not still_in_course():
            return False
        x, y = player_xy(nsmbu.status())
        print(f"walk i={i} x={x:.0f} y={y:.0f}", flush=True)
        hold_stick(1.0, 0.0, frames)
    hold_stick(0, 0, 10)
    return True


def wait_boss(timeout=45):
    """Poll until FinalKoopa or FinalKoopaJr is listed."""
    budget = int(timeout * 30)
    waited = 0
    last_print = 0
    while waited < budget:
        if not still_in_course():
            return None, nsmbu.actor_rows(radius=0)
        rows = nsmbu.actor_rows(radius=0)
        boss = nsmbu.find_profile(FINAL_KOOPA, radius=0) or nsmbu.find_profile(
            FINAL_JR, radius=0
        )
        if waited - last_print >= 45:
            x, y = player_xy(nsmbu.status())
            print(f"arena wait x={x:.0f} y={y:.0f} watch={watch_line(rows)}", flush=True)
            last_print = waited
        if boss is not None:
            return boss, rows
        nsmbu.wait_frames(9)
        waited += 9
    return None, nsmbu.actor_rows(radius=0)


def open_arena(timeout=120):
    print(nsmbu.open(PACK, area=AREA, entrance=ENTRANCE), flush=True)
    try:
        return nsmbu.wait_course(pack=PACK, timeout=timeout)
    except nsmbu.GameError as error:
        try:
            shot("enter-timeout.png")
        except nsmbu.GameError as shot_err:
            print(f"shot: {shot_err}", flush=True)
        try:
            print(nsmbu.log(tag="open", lines=40), flush=True)
            print(nsmbu.log(tag="scene", lines=20), flush=True)
        except nsmbu.GameError as log_err:
            print(f"log: {log_err}", flush=True)
        raise SystemExit(f"timeout waiting for {PACK} area {AREA}, last={error}") from error


if sys.argv[1:]:
    raise SystemExit(USAGE)
try:
    folder = out_dir()
    for child in folder.iterdir():
        if child.is_file():
            child.unlink()
    print(f"session={nsmbu.name()} out={folder}", flush=True)
    nsmbu.clear_boot_cheats()
    last = open_arena()
    print(f"course visible {last} {place_line(last)}", flush=True)
    shot("start.png")
    dump_actors("actors-start.txt", nsmbu.actor_rows(radius=0))

    try:
        st = nsmbu.wait_player(timeout=15)
    except nsmbu.GameError:
        st = nsmbu.status()
    x, y = player_xy(st)
    print(f"spawn x={x:.0f} y={y:.0f}", flush=True)
    if abs(x) <= 50 or y >= -200:
        raise SystemExit(f"no standing player after open, last=({x:.0f},{y:.0f})")
    print(f"floor y={y:.0f}", flush=True)

    prep_cheats()
    boss, rows = wait_boss(timeout=20)
    if boss is None:
        walk_right(steps=20)
        boss, rows = wait_boss(timeout=25)
    else:
        walk_right(steps=12)
        rows = nsmbu.actor_rows(radius=0)
        boss = (
            nsmbu.find_profile(FINAL_KOOPA, radius=0)
            or nsmbu.find_profile(FINAL_JR, radius=0)
            or boss
        )

    shot("arena.png")
    rows = nsmbu.actor_rows(radius=0)
    dump_actors("actors-arena.txt", rows)
    print(nsmbu.status(), flush=True)
    if boss is None:
        print("RESULT route-miss arena", flush=True)
        raise SystemExit(2)
    print(
        f"ARENA profile={int(boss['profile'])} x={boss['x']:.0f} y={boss['y']:.0f} "
        f"vx={boss.get('vx', 0):.2f} vy={boss.get('vy', 0):.2f}",
        flush=True,
    )
    print("RESULT arena-reached", flush=True)
finally:
    try:
        nsmbu.close()
    except nsmbu.GameError as error:
        print(f"close: {error}", flush=True)