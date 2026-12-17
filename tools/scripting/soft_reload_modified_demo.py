"""Demo soft_reload(inplace=True) with 1-1-modifed.szs swapped over live 1-1.szs.

Opens stock 1-1, screenshots, swaps the pack on disk, soft_reload(inplace=True)
(no world-map leave), screenshots again, leaves the game open. Restores stock
.szs on exit (disk only; in-memory course stays modified until the next reload).

    python tools/scripting/soft_reload_modified_demo.py -s reloadmod
"""
import atexit
import os
import shutil
import time

import nsmbu

session = nsmbu.session("reloadmod")
PACK = "1-1"
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
with open(os.path.join(ROOT, "game", "active"), encoding="utf-8") as f:
    ACTIVE_NAME = f.read().strip()
PACK_DIR = os.path.join(ROOT, "game", ACTIVE_NAME, "content", "Common", "course_res_pack")
LIVE = os.path.join(PACK_DIR, "1-1.szs")
MODIFIED = os.path.join(
    ROOT, "game", "usa-1.0.0", "content", "Common", "course_res_pack", "1-1-modifed.szs"
)
BACKUP = os.path.join("/tmp/nsmbu-recomp", "1-1.szs.orig-backup")
SHOT_BEFORE = "/tmp/nsmbu-recomp/soft-reload-mod-before.png"
SHOT_AFTER = "/tmp/nsmbu-recomp/soft-reload-mod-after.png"

restored = False


def restore_original():
    global restored
    if restored:
        return
    if os.path.isfile(BACKUP) and os.path.isdir(PACK_DIR):
        shutil.copy2(BACKUP, LIVE)
        print(f"restored {LIVE} from {BACKUP}", flush=True)
        restored = True


atexit.register(restore_original)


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
    ready_since = None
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
            if ready_since is None:
                ready_since = now
            elif now - ready_since >= 3.0:
                return status, full
        else:
            ready_since = None
        if now >= deadline:
            raise SystemExit(f"timeout waiting for {PACK}: {status}")
        time.sleep(0.25)


if not os.path.isfile(MODIFIED):
    raise SystemExit(f"missing modified pack: {MODIFIED}")
if not os.path.isfile(LIVE):
    raise SystemExit(f"missing live pack: {LIVE}")

os.makedirs("/tmp/nsmbu-recomp", exist_ok=True)
shutil.copy2(LIVE, BACKUP)
print(f"backup={BACKUP} size={os.path.getsize(BACKUP)}", flush=True)
print(f"modified={MODIFIED} size={os.path.getsize(MODIFIED)}", flush=True)

print(session.open(PACK), flush=True)
before, _ = wait_ready()
bx, by = float(before.player["x"]), float(before.player["y"])
print(f"before=({bx:.1f},{by:.1f}) scene={before.scene}", flush=True)
print(f"shot_before={session.screenshot(SHOT_BEFORE)}", flush=True)

shutil.copy2(MODIFIED, LIVE)
print(f"swapped modified into {LIVE} size={os.path.getsize(LIVE)}", flush=True)

t0 = time.monotonic()
session.soft_reload(inplace=True)
reload_s = time.monotonic() - t0
print(f"soft_reload_inplace_s={reload_s:.3f}", flush=True)

time.sleep(1.0)
after = session.status()
full = full_status()
if after.scene in ("", "Boot", "Flow", "Map") and not full.get("course"):
    raise SystemExit(f"left course after inplace pack reload: {after} {full}")
if not full.get("area") or not full.get("course"):
    raise SystemExit(f"area/course cleared after inplace pack reload: {after} {full}")
ax, ay = float(after.player["x"]), float(after.player["y"])
print(f"after=({ax:.1f},{ay:.1f}) scene={after.scene}", flush=True)
print(f"shot_after={session.screenshot(SHOT_AFTER)}", flush=True)
print(
    "ok (inplace pack reload; game left open with modified pack; stock .szs restored on script exit)",
    flush=True,
)
