"""Phase 2b soft_reload(inplace=True): keep CourseTask and reparse course bins.

    python tools/scripting/soft_reload_inplace_smoke.py -s softreload2b
"""
import time

import nsmbu

session = nsmbu.session("softreload2b")
PACK = "1-1"
SHOT = "/tmp/nsmbu-recomp/soft-reload-inplace-after.png"


def full_status():
    return session.exchange({"cmd": "status"})


def course_ready(status, full, pack=PACK):
    # Directed open can keep scene=Map while AreaTask is already live
    # (player z often still 3000). Require area+course flags and a floor pose.
    if status.scene in ("", "Boot", "Flow"):
        return False
    if status.pack != pack:
        return False
    if not full.get("area") or not full.get("course"):
        return False
    player = status.player
    if not player:
        return False
    x = float(player.get("x", 0))
    y = float(player.get("y", 0))
    return abs(x) > 50 and y < -200


def wait_ready(timeout=180):
    deadline = time.monotonic() + timeout
    last_print = 0.0
    while True:
        status = session.status()
        full = full_status()
        session.pulse(status)
        now = time.monotonic()
        if now - last_print >= 2.0:
            print(
                f"{status} area={full.get('area')} course={full.get('course')}",
                flush=True,
            )
            last_print = now
        if course_ready(status, full):
            return status, full
        if now >= deadline:
            raise SystemExit(f"timeout waiting for {PACK}: {status}")
        time.sleep(0.25)


print(session.open(PACK), flush=True)
before, _ = wait_ready()
bx, by, bz = (
    float(before.player["x"]),
    float(before.player["y"]),
    float(before.player["z"]),
)
print(f"before=({bx:.1f},{by:.1f},{bz:.1f}) scene={before.scene}", flush=True)

session.soft_reload(inplace=True)
time.sleep(0.5)
status = session.status()
full = full_status()
session.pulse(status)
print(f"after={status} area={full.get('area')} course={full.get('course')}", flush=True)

if status.scene in ("", "Boot", "Flow"):
    raise SystemExit(f"lost course after inplace soft_reload: {status}")
if not full.get("area") or not full.get("course"):
    raise SystemExit(f"area/course cleared after inplace soft_reload: {status} {full}")
if not status.player:
    raise SystemExit(f"no player after inplace soft_reload: {status}")

ax, ay, az = (
    float(status.player["x"]),
    float(status.player["y"]),
    float(status.player["z"]),
)
print(f"pose=({ax:.1f},{ay:.1f},{az:.1f})", flush=True)
print(f"shot={session.screenshot(SHOT)}", flush=True)
session.close()
print("ok", flush=True)
