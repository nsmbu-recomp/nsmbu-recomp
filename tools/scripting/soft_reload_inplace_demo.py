"""Demo Phase 2b soft_reload(inplace=True): stay in 1-1, no world-map leave.

Screenshots before/after and prints reload wall time.

    python tools/scripting/soft_reload_inplace_demo.py -s softreload2b
"""
import time

import nsmbu

session = nsmbu.session("softreload2b")
PACK = "1-1"
SHOT_BEFORE = "/tmp/nsmbu-recomp/soft-reload-inplace-before.png"
SHOT_AFTER = "/tmp/nsmbu-recomp/soft-reload-inplace-after.png"


def full_status():
    return session.exchange({"cmd": "status"})


def course_ready(status, full, pack=PACK):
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
print(
    f"before scene={before.scene} pack={before.pack} "
    f"player=({float(before.player['x']):.0f},{float(before.player['y']):.0f})",
    flush=True,
)
print(f"shot_before={session.screenshot(SHOT_BEFORE)}", flush=True)

t0 = time.monotonic()
session.soft_reload(inplace=True)
reload_s = time.monotonic() - t0

time.sleep(0.35)
after = session.status()
full = full_status()
session.pulse(after)
print(
    f"after scene={after.scene} pack={after.pack} "
    f"area={full.get('area')} course={full.get('course')} "
    f"player=({float(after.player['x']):.0f},{float(after.player['y']):.0f})",
    flush=True,
)
print(f"inplace_reload_ms={reload_s * 1000:.0f}", flush=True)
print(f"shot_after={session.screenshot(SHOT_AFTER)}", flush=True)

if after.scene in ("", "Boot", "Flow"):
    raise SystemExit(f"left course during inplace reload: {after}")
if not full.get("area") or not full.get("course"):
    raise SystemExit(f"area/course cleared: {after} {full}")
if after.pack != PACK:
    raise SystemExit(f"pack changed: {after.pack}")

print("ok (game left open)", flush=True)
