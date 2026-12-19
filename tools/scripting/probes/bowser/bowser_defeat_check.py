"""Force-defeat 8-43 arena Bowser and hold for the post-defeat 0x334 crash.

    nsmbu-agent py -s bowser77 probes/bowser/bowser_defeat_check.py

Opens area 3 entrance 11, walks through the intro demo, force-damages
FinalKoopa (374) via Boss::startBattleEdDemo, skips the BattleEd land gate,
then waits through the post-defeat beat (staff-roll balloons 841/842).
Pass is RESULT defeat-held with no crash.
"""

from pathlib import Path

import nsmbu

PACK = "8-43"
AREA = 3
ENTRANCE = 11
CROSS_X = 2300.0
BOWSER = 374
BALLOON = (841, 842)  # StaffRollChibiYoshiBalloon*


def out_dir():
    path = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / nsmbu.name()
    path.mkdir(parents=True, exist_ok=True)
    return path


def player_xy(status):
    player = status.player or {}
    return float(player.get("x", 0)), float(player.get("y", 0))


def course_visible(status):
    return status.pack == PACK and status.area and status.course


def hold_stick(x, y, frames):
    nsmbu.stick(x, y, frames=frames)
    return nsmbu.wait_step(frames)


def shot(name):
    path = out_dir() / name
    written = nsmbu.screenshot(str(path))
    print(f"shot {written}", flush=True)
    return written


def actor_map():
    rows = nsmbu.actor_rows(limit=64, radius=0)
    found = {int(row["profile"]): (row["x"], row["y"]) for row in rows}
    return found, nsmbu.actors(limit=64, radius=0) or ""


def walk_intro():
    stalled_x = None
    yanked = False
    for i in range(50):
        x, y = player_xy(nsmbu.status())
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
        after, _ = player_xy(nsmbu.status())
        if before >= 1850 and abs(after - before) < 8:
            stalled_x = after
    hold_stick(0, 0, 10)
    for t in range(40):
        nsmbu.wait_frames(15)
        st = nsmbu.status()
        x, y = player_xy(st)
        print(f"demo-wait t={t} x={x:.0f} y={y:.0f}", flush=True)
        actors, _ = actor_map()
        if BOWSER in actors and x >= 2200:
            hold_stick(1.0, 0.0, 20)
            hold_stick(-1.0, 0.0, 20)
            hold_stick(0, 0, 5)
            nx, _ = player_xy(nsmbu.status())
            if abs(nx - x) > 15:
                print(f"control back x={nx:.0f}", flush=True)
                shot("fight-start.png")
                return
        if t in (10, 20, 30):
            shot(f"demo-wait-{t}.png")
    shot("fight-start.png")


def keep_alive(tag=""):
    """Star + land-force only. Do not teleport — BattleEd walks Mario itself."""
    nsmbu.settings(cheatsEnabled=True, infiniteTime=True, superStar=True, noclip=False)
    px, py = player_xy(nsmbu.status())
    if tag:
        print(f"alive {tag} ({px:.0f},{py:.0f})", flush=True)
    return px, py


def force_defeat(budget_s=60):
    """Force BattleEd, skip land/phase gates, leave Mario where the demo puts him."""
    budget = int(budget_s * 30)
    waited = 0
    while waited < budget:
        st = nsmbu.status()
        if not course_visible(st):
            print(f"left course before force {st}", flush=True)
            return "left-course"
        actors, raw = actor_map()
        if BOWSER not in actors:
            print("bowser missing before force", flush=True)
            print(raw[:500], flush=True)
            nsmbu.wait_frames(15)
            waited += 15
            continue
        bx, by = actors[BOWSER]
        px, py = player_xy(st)
        print(
            f"force profile={BOWSER} player=({px:.0f},{py:.0f}) bowser=({bx:.0f},{by:.0f})",
            flush=True,
        )
        nsmbu.settings(cheatsEnabled=True, infiniteTime=True, superStar=True, noclip=False)
        hold_stick(0, 0, 10)
        shot("pre-force.png")
        try:
            nsmbu.force_damage(BOWSER)
        except nsmbu.GameError as error:
            print(f"force_damage failed: {error}", flush=True)
            nsmbu.wait_frames(15)
            waited += 15
            continue
        print("force_damage ok", flush=True)
        try:
            keep_alive("post-force")
            shot("post-force.png")
        except nsmbu.GameError as error:
            print(f"post-force died: {error}", flush=True)
            return "crash"
        skipped = False
        for i in range(20):
            nsmbu.wait_frames(12)
            try:
                keep_alive(f"t={i}")
                demo = nsmbu.boss_demo()
            except nsmbu.GameError as error:
                print(f"post-force t={i} died: {error}", flush=True)
                return "crash"
            phase = int(demo.get("phase", -1))
            flag = int(demo.get("flag", -1))
            state = int(demo.get("state", 0))
            print(
                f"post-force t={i} phase={phase} flag={flag} state={state:08x} "
                f"bowser={BOWSER in actor_map()[0]}",
                flush=True,
            )
            if phase in (1, 2, 3, 9, 10, 11, 12) and flag == 1:
                try:
                    demo = nsmbu.boss_demo(skip_land=True)
                    print(f"skip land -> phase={demo.get('phase')}", flush=True)
                    skipped = True
                except nsmbu.GameError as error:
                    print(f"skip land failed: {error}", flush=True)
                    return "crash"
            if i in (0, 5, 10, 19):
                shot(f"post-force-{i}.png")
        if not skipped:
            try:
                demo = nsmbu.boss_demo(skip_land=True)
                print(f"skip land late -> phase={demo.get('phase')}", flush=True)
            except nsmbu.GameError as error:
                print(f"skip land late failed: {error}", flush=True)
                return "crash"
        return "forced"
    shot("force-timeout.png")
    return "timeout"


def guest_334_in_log():
    log = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / nsmbu.name() / "logs" / "nsmbu.log"
    try:
        return "00000334" in log.read_text(errors="replace")
    except OSError:
        return False


def hold_after_defeat(seconds=120):
    """Pass when balloons appear, or BattleEd reaches course-out without 0x334."""
    nsmbu.settings(cheatsEnabled=True, infiniteTime=True, superStar=True, noclip=False)
    start_frames = int(nsmbu.status().frame)
    budget = int(seconds * 30)
    stuck_since_frame = None
    stuck_key = None
    seen_phase = -1
    while int(nsmbu.status().frame) - start_frames < budget:
        try:
            st = nsmbu.status()
        except nsmbu.GameError as error:
            print(f"status failed during hold: {error} seen_phase={seen_phase}", flush=True)
            if guest_334_in_log():
                return "crash-334"
            if seen_phase >= 9:
                return "course-out"
            return "crash"
        try:
            demo = nsmbu.boss_demo()
            key = (int(demo.get("phase", -1)), int(demo.get("flag", -1)))
            seen_phase = max(seen_phase, key[0])
        except nsmbu.GameError as error:
            print(f"boss_demo during hold: {error}", flush=True)
            key = (-1, -1)
        if not course_visible(st) and st.scene in ("CourseSelect", "Map"):
            print(f"left course during hold {st} demo={key} seen={seen_phase}", flush=True)
            shot("hold-left-course.png")
            if guest_334_in_log():
                return "crash-334"
            if seen_phase >= 9 or key[0] >= 13:
                return "course-out"
            return "left-course"
        keep_alive("hold")
        actors, raw = actor_map()
        balloons = [p for p in BALLOON if p in actors]
        if balloons:
            print(f"balloon actors {balloons}", flush=True)
            shot("post-balloon.png")
            print(raw[:800], flush=True)
            return "balloons"
        frame = int(st.frame)
        if key == stuck_key:
            if stuck_since_frame is None:
                stuck_since_frame = frame
            elif frame - stuck_since_frame >= 240 and key[0] in (2, 3, 9, 10, 11, 12):
                try:
                    demo = nsmbu.boss_demo(skip_land=True)
                    print(f"hold re-skip land phase={demo.get('phase')}", flush=True)
                    stuck_since_frame = frame
                except nsmbu.GameError as error:
                    print(f"hold re-skip failed: {error}", flush=True)
                    return "crash"
            elif frame - stuck_since_frame >= 900:
                print(
                    f"soft-lock boss_demo={key} bowser={BOWSER in actors} seen={seen_phase}",
                    flush=True,
                )
                shot("hold-stuck.png")
                if seen_phase >= 13 and not guest_334_in_log():
                    return "course-out"
                return "stuck"
        else:
            stuck_key = key
            stuck_since_frame = frame
        elapsed = (frame - start_frames) // 30
        if elapsed % 5 == 0:
            print(f"hold t={elapsed} {st} demo={key} balloons={balloons}", flush=True)
        if elapsed in (10, 30, 60, 90):
            shot(f"hold-{elapsed}.png")
        nsmbu.wait_frames(15)
    shot("hold-done.png")
    return "timeout"


try:
    folder = out_dir()
    for child in folder.iterdir():
        if child.is_file():
            child.unlink()
    print(f"session={nsmbu.name()} out={folder}", flush=True)

    nsmbu.clear_boot_cheats()
    print(nsmbu.open(PACK, area=AREA, entrance=ENTRANCE), flush=True)
    nsmbu.wait_course(pack=PACK, timeout=120)
    nsmbu.settings(cheatsEnabled=True, infiniteTime=True, superStar=False, noclip=False)
    shot("start.png")
    walk_intro()
    result = force_defeat()
    if result == "timeout":
        print("RESULT force-timeout", flush=True)
        raise SystemExit(2)
    if result == "left-course":
        print("RESULT left-course", flush=True)
        raise SystemExit(2)
    if result == "crash":
        print("RESULT crash-during-force", flush=True)
        raise SystemExit(1)
    print(f"defeat path={result}; holding", flush=True)
    hold = hold_after_defeat(90)
    if hold == "balloons":
        print("RESULT defeat-held", flush=True)
        raise SystemExit(0)
    if hold == "course-out":
        print("RESULT defeat-course-out", flush=True)
        raise SystemExit(0)
    if hold == "stuck":
        print("RESULT soft-lock", flush=True)
        raise SystemExit(2)
    if hold == "left-course":
        print("RESULT left-course", flush=True)
        raise SystemExit(2)
    if hold == "crash-334":
        print("RESULT crash-00000334", flush=True)
        raise SystemExit(1)
    if hold == "crash":
        print("RESULT crash-during-hold", flush=True)
        raise SystemExit(1)
    print("RESULT no-balloons", flush=True)
    raise SystemExit(2)
finally:
    try:
        nsmbu.close()
    except nsmbu.GameError as error:
        print(f"close: {error}", flush=True)