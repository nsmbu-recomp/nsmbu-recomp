"""Force-defeat 8-43 arena Bowser and hold for the post-defeat 0x334 crash.

    python tools/scripting/bowser_defeat_check.py -s bowser77

Opens area 3 entrance 11, walks through the intro demo, force-damages
FinalKoopa (374) via Boss::startBattleEdDemo, then waits through the
post-defeat beat (staff-roll balloons 841/842 often appear). Pass is
RESULT defeat-held with no crash.
"""

import sys
import time
from pathlib import Path

import nsmbu

session = nsmbu.session("bowser77")

PACK = "8-43"
AREA = 3
ENTRANCE = 11
CROSS_X = 2300.0
BOWSER = 374
BALLOON = (841, 842)  # StaffRollChibiYoshiBalloon*


def out_dir():
    path = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / session.name
    path.mkdir(parents=True, exist_ok=True)
    return path


def player_xy(status):
    player = status.player or {}
    return float(player.get("x", 0)), float(player.get("y", 0))


def full_status():
    return session.exchange({"cmd": "status"})


def course_visible(status, full):
    return status.pack == PACK and bool(full.get("area")) and bool(full.get("course"))


def hold_stick(x, y, frames):
    before = float(session.status().step)
    session.stick(x, y, frames=frames)
    deadline = time.monotonic() + max(8.0, frames / 30.0)
    target = before + frames
    last = None
    while True:
        last = session.status()
        if float(last.step) >= target - 1:
            return last
        if time.monotonic() >= deadline:
            return last
        time.sleep(0.05)


def shot(name):
    path = out_dir() / name
    written = session.screenshot(str(path))
    print(f"shot {written}", flush=True)
    return written


def parse_actors():
    """Return {profile: (x, y)} for watched profiles near the player."""
    text = session.actors(limit=64, radius=0) or ""
    found = {}
    for line in text.splitlines():
        if "profile=" not in line:
            continue
        try:
            parts = dict(
                part.split("=", 1) for part in line.replace(",", " ").split() if "=" in part
            )
            prof = int(parts.get("profile", -1))
            found[prof] = (float(parts.get("x", 0)), float(parts.get("y", 0)))
        except (TypeError, ValueError):
            continue
    return found, text


def wait_arena():
    deadline = time.monotonic() + 120
    while time.monotonic() < deadline:
        last = session.status()
        full = full_status()
        session.pulse(last)
        if course_visible(last, full):
            x, y = player_xy(last)
            if abs(x) > 50 and y < -200:
                print(f"course visible {last}", flush=True)
                return last
        time.sleep(0.4)
    raise SystemExit("timeout waiting for arena")


def walk_intro():
    stalled_x = None
    yanked = False
    for i in range(50):
        x, y = player_xy(session.status())
        print(f"walk i={i} x={x:.0f} y={y:.0f}", flush=True)
        if stalled_x is not None and x - stalled_x > 200:
            yanked = True
            print(f"demo yank from {stalled_x:.0f} to {x:.0f}", flush=True)
        if x >= CROSS_X and yanked:
            break
        if x >= 2500:
            break
        before = x
        hold_stick(1.0, 0.0, 40)
        after, _ = player_xy(session.status())
        if before >= 1850 and abs(after - before) < 8:
            stalled_x = after
    hold_stick(0, 0, 10)
    for t in range(40):
        time.sleep(0.5)
        st = session.status()
        x, y = player_xy(st)
        print(f"demo-wait t={t} x={x:.0f} y={y:.0f}", flush=True)
        actors, _ = parse_actors()
        if BOWSER in actors and x >= 2200:
            hold_stick(1.0, 0.0, 20)
            hold_stick(-1.0, 0.0, 20)
            hold_stick(0, 0, 5)
            nx, _ = player_xy(session.status())
            if abs(nx - x) > 15:
                print(f"control back x={nx:.0f}", flush=True)
                shot("fight-start.png")
                return
        if t in (10, 20, 30):
            shot(f"demo-wait-{t}.png")
    shot("fight-start.png")


def force_defeat(budget_s=60):
    """Wait for FinalKoopa, lift Mario with Noclip, then start BattleEdDemo.

    Retail kill is Jr's clown car; force_damage skips that. Bowser's
    end-demo crush still kills floor Mario, so Noclip + height first.
    """
    deadline = time.monotonic() + budget_s
    while time.monotonic() < deadline:
        st = session.status()
        full = full_status()
        if not course_visible(st, full):
            print(f"left course before force {st}", flush=True)
            return "left-course"
        actors, raw = parse_actors()
        if BOWSER not in actors:
            print("bowser missing before force", flush=True)
            print(raw[:500], flush=True)
            time.sleep(0.5)
            continue
        bx, by = actors[BOWSER]
        px, py = player_xy(st)
        print(f"force profile={BOWSER} player=({px:.0f},{py:.0f}) bowser=({bx:.0f},{by:.0f})", flush=True)
        # Noclip on the floor: end-demo crush and pits stay off; stay on camera.
        session.settings(cheatsEnabled=True, infiniteTime=True, superStar=True, noclip=True)
        floor_y = min(py, by + 80) if by < -200 else py
        session.teleport(px, floor_y)
        hold_stick(0, 0, 10)
        # Let BattleStDemo finish so BossDemo is in BattleIn before the flag is set.
        print("wait BattleIn", flush=True)
        time.sleep(8.0)
        alive = session.status()
        ax, ay = player_xy(alive)
        print(f"safe at ({ax:.0f},{ay:.0f}) noclip+star", flush=True)
        shot("pre-force.png")
        try:
            session.force_damage(BOWSER)
        except nsmbu.GameError as error:
            print(f"force_damage failed: {error}", flush=True)
            time.sleep(0.5)
            continue
        print("force_damage ok", flush=True)
        shot("post-force.png")
        return "forced"
    shot("force-timeout.png")
    return "timeout"


def hold_after_defeat(seconds=90):
    """Stay alive through post-defeat actors (balloon Yoshis, scene change)."""
    # Keep Noclip + Star so a late stomp or lava cannot dump us to CourseSelect.
    session.settings(cheatsEnabled=True, infiniteTime=True, superStar=True, noclip=True)
    start = time.monotonic()
    saw_balloon = False
    while time.monotonic() - start < seconds:
        try:
            st = session.status()
        except nsmbu.GameError as error:
            print(f"status failed during hold: {error}", flush=True)
            return False
        full = full_status()
        if not course_visible(st, full) and st.scene in ("CourseSelect", "Map"):
            # Death or early exit before the post-defeat beat.
            print(f"left course during hold {st}", flush=True)
            shot("hold-left-course.png")
            return False
        actors, raw = parse_actors()
        balloons = [p for p in BALLOON if p in actors]
        if balloons and not saw_balloon:
            saw_balloon = True
            print(f"balloon actors {balloons}", flush=True)
            shot("post-balloon.png")
            print(raw[:800], flush=True)
        elapsed = int(time.monotonic() - start)
        if elapsed % 5 == 0:
            print(f"hold t={elapsed} {st} balloons={balloons}", flush=True)
        if elapsed in (10, 30, 60):
            shot(f"hold-{elapsed}.png")
        time.sleep(1.0)
    shot("hold-done.png")
    return True


def main(argv):
    if argv:
        raise SystemExit("usage: python tools/scripting/bowser_defeat_check.py -s NAME")
    folder = out_dir()
    for child in folder.iterdir():
        if child.is_file():
            child.unlink()
    print(f"session={session.name} out={folder}", flush=True)

    settings = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / session.name / "settings.ini"
    if settings.is_file():
        text = settings.read_text()
        for key in ("noclip=1", "superStar=1"):
            text = text.replace(key, key[:-1] + "0")
        settings.write_text(text)

    print(session.open(PACK, area=AREA, entrance=ENTRANCE), flush=True)
    wait_arena()
    session.settings(cheatsEnabled=True, infiniteTime=True, superStar=False, noclip=False)
    shot("start.png")
    walk_intro()
    result = force_defeat()
    if result == "timeout":
        print("RESULT force-timeout", flush=True)
        return 2
    if result == "left-course":
        print("RESULT left-course", flush=True)
        return 2
    print(f"defeat path={result}; holding", flush=True)
    if not hold_after_defeat(90):
        print("RESULT crash-during-hold", flush=True)
        return 1
    print("RESULT defeat-held", flush=True)
    return 0


if __name__ == "__main__":
    code = 1
    try:
        code = main(sys.argv[1:])
    finally:
        try:
            session.close()
        except nsmbu.GameError as error:
            print(f"close: {error}", flush=True)
    raise SystemExit(code)
