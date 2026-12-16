"""Issue 77: final Bowser fight in 8-43 area 3 (and bridge when needed).

    python tools/scripting/bowser_bridge.py -s bowser77

Opens The Final Battle straight into area 3 (course3.bin, checkpoint
entrance 11) so the arena fight loads without beating bridge Bowser.
Entrance 7 is FinalBoss create and leaves Mario invisible on a directed
open. Area 3 places FinalKoopa (profile 374) and FinalKoopaJr (725).
Screenshots land in .tmp/game-verify/<session>/. Exit 0 when 374 or 725
is in the actor list. Exit 2 when the arena never loads them.
"""

import sys
import time
from pathlib import Path

import nsmbu

PACK = "8-43"
# Area 3 = course3.bin. Entrance 11 (checkpoint) uses normal player create so
# Mario draws. Entrance 7 is FinalBoss: retail initialFinalBoss is empty, and a
# directed open never leaves DemoCreate, so the player stays invisible.
AREA = 3
ENTRANCE = 11
FINAL_KOOPA = 374
FINAL_JR = 725
WATCH = (714, 715, 689, 690, 374, 725, 691, 716, 265)

USAGE = "usage: python tools/scripting/bowser_bridge.py -s NAME"


def out_dir():
    path = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / nsmbu.session_name()
    path.mkdir(parents=True, exist_ok=True)
    return path


def player_xy(status):
    player = status.player or {}
    return float(player.get("x", 0)), float(player.get("y", 0))


def full_status():
    return nsmbu.exchange({"cmd": "status"})


def place_line(full):
    return (
        f"area={full.get('area')} course={full.get('course')} map={full.get('map')} "
        f"node={full.get('node_name')} lock={full.get('map_lock')}"
    )


def course_visible(status, full):
    """True when 8-43's area is live.

    scene stays Map on a directed open after the course is already drawn.
    Player height is not the test: that read can stay on the map actor.
    """
    return status.pack == PACK and bool(full.get("area")) and bool(full.get("course"))


def wait_course(timeout=120):
    """Open 8-43 area 3 and wait until its area stays live. Do not call goto."""
    deadline = time.monotonic() + timeout
    # --area 3 --entrance 7 arms a story checkpoint so setCourse_Story
    # starts in course3.bin at FinalBoss entrance 7.
    print(
        nsmbu.open(PACK, f"--area={AREA}", f"--entrance={ENTRANCE}"),
        flush=True,
    )
    last = None
    stable = 0.0
    last_print = 0.0
    while True:
        last = nsmbu.status()
        full = full_status()
        nsmbu.pulse(last)
        now = time.monotonic()
        if now - last_print >= 2.0:
            print(f"{last} {place_line(full)}", flush=True)
            last_print = now
        if course_visible(last, full):
            if stable == 0.0:
                stable = now
            elif now - stable >= 2.0:
                print(f"course visible {last} {place_line(full)}", flush=True)
                return last
        else:
            stable = 0.0
        if now >= deadline:
            try:
                shot("enter-timeout.png")
            except nsmbu.GameError as error:
                print(f"shot: {error}", flush=True)
            try:
                print(nsmbu.log(tag="open", lines=40), flush=True)
                print(nsmbu.log(tag="scene", lines=20), flush=True)
            except nsmbu.GameError as error:
                print(f"log: {error}", flush=True)
            raise SystemExit(f"timeout waiting for {PACK} area {AREA}, last={last}")
        time.sleep(0.4)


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


def actor_rows(radius=8000):
    text = nsmbu.actors(limit=64, radius=radius)
    rows = []
    for line in text.splitlines():
        if not line.startswith("profile="):
            continue
        fields = {}
        for part in line.split():
            if "=" not in part:
                continue
            key, value = part.split("=", 1)
            fields[key] = float(value)
        if "profile" in fields:
            rows.append(fields)
    return rows


def watch_line(rows):
    found = []
    for row in rows:
        profile = int(row["profile"])
        if profile in WATCH:
            found.append(f"{profile}@({row['x']:.0f},{row['y']:.0f})")
    return " ".join(found) if found else "-"


def ensure_checked(name, on=True):
    deadline = time.monotonic() + 8
    want = 1 if on else 0
    while True:
        item = nsmbu.overlay().find(name)
        if item is not None and item.get("checked") == want:
            return
        if item is not None:
            nsmbu.overlay_click(name)
        if time.monotonic() >= deadline:
            raise SystemExit(f"timeout setting {name}={want}")
        time.sleep(0.15)


def enable_flight():
    nsmbu.overlay_open("cheats")
    ensure_checked("Enable cheats")
    ensure_checked("Infinite time")
    ensure_checked("Super Star", on=False)
    ensure_checked("Noclip")
    nsmbu.overlay_close()
    time.sleep(0.3)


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


def find_profile(rows, profile):
    for row in rows:
        if int(row["profile"]) == profile:
            return row
    return None


def still_in_course():
    status = nsmbu.status()
    try:
        full = full_status()
    except nsmbu.GameError:
        return False
    if status.scene == "CourseSelect" or not full.get("area"):
        print(f"left course {status} {place_line(full)}", flush=True)
        return False
    return True


def fly_toward(target_x, target_y, steps=24):
    for i in range(steps):
        if not still_in_course():
            return False
        x, y = player_xy(nsmbu.status())
        print(f"fly i={i} x={x:.0f} y={y:.0f} aim=({target_x:.0f},{target_y:.0f})", flush=True)
        if abs(x - target_x) < 80 and abs(y - target_y) < 80:
            hold_stick(0, 0, 10)
            return True
        sx = 1.0 if x < target_x - 40 else -1.0 if x > target_x + 40 else 0.0
        sy = 0.0
        if y > target_y + 40:
            sy = -1.0
        elif y < target_y - 40:
            sy = 0.5
        hold_stick(sx, sy, 40)
    return True


def wait_boss(timeout=45):
    """Poll until FinalKoopa or FinalKoopaJr is listed."""
    deadline = time.monotonic() + timeout
    last_print = 0.0
    while time.monotonic() < deadline:
        if not still_in_course():
            return None, actor_rows(radius=0)
        rows = actor_rows(radius=0)
        boss = find_profile(rows, FINAL_KOOPA) or find_profile(rows, FINAL_JR)
        now = time.monotonic()
        if now - last_print >= 1.5:
            x, y = player_xy(nsmbu.status())
            print(f"arena wait x={x:.0f} y={y:.0f} watch={watch_line(rows)}", flush=True)
            last_print = now
        if boss is not None:
            return boss, rows
        time.sleep(0.3)
    return None, actor_rows(radius=0)


def main(argv):
    if argv:
        raise SystemExit(USAGE)
    if not nsmbu.cli_session():
        nsmbu.session("bowser77")
    folder = out_dir()
    for child in folder.iterdir():
        if child.is_file():
            child.unlink()
    print(f"session={nsmbu.session_name()} out={folder}", flush=True)
    # Clear a leftover noclip/star from an older session settings.ini.
    settings = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / nsmbu.session_name() / "settings.ini"
    if settings.is_file():
        text = settings.read_text()
        for key in ("noclip=1", "superStar=1"):
            text = text.replace(key, key[:-1] + "0")
        settings.write_text(text)
    wait_course()
    shot("start.png")
    dump_actors("actors-start.txt", actor_rows(radius=0))

    floor_y = None
    deadline = time.monotonic() + 15
    while time.monotonic() < deadline:
        x, y = player_xy(nsmbu.status())
        print(f"spawn x={x:.0f} y={y:.0f}", flush=True)
        # Area 3 FinalBoss spawn is near bin (384, 976) → live y ≈ -976.
        if abs(x) > 50 and y < -200:
            floor_y = y
            break
        time.sleep(0.3)
    if floor_y is None:
        x, y = player_xy(nsmbu.status())
        raise SystemExit(f"no standing player after open, last=({x:.0f},{y:.0f})")
    print(f"floor y={floor_y:.0f}", flush=True)

    boss, rows = wait_boss(timeout=20)
    if boss is None:
        enable_flight()
        # FinalKoopa bin x≈2768; live y negated. Fly toward the arena center.
        fly_toward(2500, floor_y, steps=20)
        boss, rows = wait_boss(timeout=25)
    else:
        # Still enable flight so we can move next to the boss for the shot.
        enable_flight()

    if boss is not None:
        fly_toward(float(boss["x"]), float(boss["y"]), steps=16)
        rows = actor_rows(radius=0)
        boss = find_profile(rows, FINAL_KOOPA) or find_profile(rows, FINAL_JR) or boss

    shot("arena.png")
    rows = actor_rows(radius=0)
    dump_actors("actors-arena.txt", rows)
    print(nsmbu.status(), flush=True)
    if boss is None:
        print("RESULT route-miss arena", flush=True)
        return 2
    print(
        f"ARENA profile={int(boss['profile'])} x={boss['x']:.0f} y={boss['y']:.0f} "
        f"vx={boss.get('vx', 0):.2f} vy={boss.get('vy', 0):.2f}",
        flush=True,
    )
    print("RESULT arena-reached", flush=True)
    return 0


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
