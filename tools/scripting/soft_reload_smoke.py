"""Phase 2a soft_reload: leave/re-enter 1-1 and restore Mario's pose.

    python tools/scripting/soft_reload_smoke.py -s softreload
"""
import time

import nsmbu

session = nsmbu.session("softreload")
PACK = "1-1"
SHOT = "/tmp/nsmbu-recomp/soft-reload-after.png"


def full_status():
    return session.exchange({"cmd": "status"})


def course_up(status, full, pack=PACK):
    if status.scene in ("", "Boot", "Flow"):
        return False
    return status.pack == pack and bool(full.get("area")) and bool(full.get("course"))


def player_xy(status):
    player = status.player
    if not player:
        return None
    x = float(player.get("x", 0))
    y = float(player.get("y", 0))
    if abs(x) <= 50 or y >= -200:
        return None
    return x, y


def wait_ready(timeout=180):
    deadline = time.monotonic() + timeout
    last_print = 0.0
    while True:
        status = session.status()
        full = full_status()
        session.pulse(status)
        pos = player_xy(status)
        now = time.monotonic()
        if now - last_print >= 2.0:
            print(
                f"{status} area={full.get('area')} course={full.get('course')}",
                flush=True,
            )
            last_print = now
        if course_up(status, full) and pos is not None:
            return status
        if now >= deadline:
            raise SystemExit(f"timeout waiting for {PACK}: {status}")
        time.sleep(0.25)


print(session.open(PACK), flush=True)
before = wait_ready()
bx, by, bz = (
    float(before.player["x"]),
    float(before.player["y"]),
    float(before.player["z"]),
)
print(f"before=({bx:.1f},{by:.1f},{bz:.1f})", flush=True)

after = session.soft_reload(timeout=180)
deadline = time.monotonic() + 30
while True:
    status = session.status()
    session.pulse(status)
    if status.player:
        after = status
        break
    if time.monotonic() >= deadline:
        raise SystemExit(f"no player after soft_reload: {status}")
    time.sleep(0.25)

ax, ay, az = (
    float(after.player["x"]),
    float(after.player["y"]),
    float(after.player["z"]),
)
print(f"after=({ax:.1f},{ay:.1f},{az:.1f})", flush=True)
if abs(ax - bx) > 32 or abs(ay - by) > 32:
    raise SystemExit(f"pose not restored: before=({bx},{by}) after=({ax},{ay})")

print(f"shot={session.screenshot(SHOT)}", flush=True)
session.close()
print("ok", flush=True)
