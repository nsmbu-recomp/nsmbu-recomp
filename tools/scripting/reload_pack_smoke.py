"""Leave 1-1 and re-enter with session.reload_pack (Phase 1 hot reload).

    python tools/scripting/reload_pack_smoke.py -s reload

Does not edit the .szs on disk.
It only proves leave + re-enter restores a live course.
"""
import time

import nsmbu

session = nsmbu.session("reload")
PACK = "1-1"
SHOT_BEFORE = "/tmp/nsmbu-recomp/reload-before.png"
SHOT_AFTER = "/tmp/nsmbu-recomp/reload-after.png"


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


def wait_ready(pack=PACK, timeout=180):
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
        if course_up(status, full, pack) and pos is not None:
            return status, full
        if now >= deadline:
            raise SystemExit(f"timeout waiting for {pack}: {status}")
        time.sleep(0.25)


print(session.open(PACK), flush=True)
before, before_full = wait_ready()
print(
    f"before pack={before.pack} course_file={before_full.get('course_file')} "
    f"entrance={before_full.get('entrance')}",
    flush=True,
)
print(f"shot_before={session.screenshot(SHOT_BEFORE)}", flush=True)

after = session.reload_pack(timeout=180)
after_full = full_status()
print(f"after={after} area={after_full.get('area')} course={after_full.get('course')}", flush=True)

deadline = time.monotonic() + 180
while True:
    status = session.status()
    full = full_status()
    session.pulse(status)
    if course_up(status, full) and player_xy(status) is not None:
        after = status
        after_full = full
        break
    if time.monotonic() >= deadline:
        raise SystemExit(f"timeout after reload: {status}")
    time.sleep(0.25)

if after.pack != PACK:
    raise SystemExit(f"pack after reload: {after.pack!r}")
if not after_full.get("area") or not after_full.get("course"):
    raise SystemExit("course not live after reload")

print(f"shot_after={session.screenshot(SHOT_AFTER)}", flush=True)
session.close()
print("ok", flush=True)
