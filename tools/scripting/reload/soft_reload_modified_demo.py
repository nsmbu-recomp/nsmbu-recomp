"""Demo soft_reload(inplace=True) with 1-1-modifed.szs swapped over live 1-1.szs.

Opens stock 1-1, screenshots, swaps the pack on disk, soft_reload(inplace=True)
(no world-map leave), screenshots again, leaves the game open. Restores stock
.szs on exit (disk only; in-memory course stays modified until the next reload).

    nsmbu-agent py -s reloadmod reload/soft_reload_modified_demo.py
"""
import atexit
import os
import shutil
import time

import nsmbu

PACK = "1-1"
ROOT = nsmbu.ROOT
with open(os.path.join(ROOT, "game", "active"), encoding="utf-8") as handle:
    ACTIVE_NAME = handle.read().strip()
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

if not os.path.isfile(MODIFIED):
    raise SystemExit(f"missing modified pack: {MODIFIED}")
if not os.path.isfile(LIVE):
    raise SystemExit(f"missing live pack: {LIVE}")

os.makedirs("/tmp/nsmbu-recomp", exist_ok=True)
shutil.copy2(LIVE, BACKUP)
print(f"backup={BACKUP} size={os.path.getsize(BACKUP)}", flush=True)
print(f"modified={MODIFIED} size={os.path.getsize(MODIFIED)}", flush=True)

print(nsmbu.open(PACK), flush=True)
before = nsmbu.wait_course(pack=PACK)
nsmbu.wait_frames(180)
before = nsmbu.status()
bx, by = float(before.player["x"]), float(before.player["y"])
print(f"before=({bx:.1f},{by:.1f}) scene={before.scene}", flush=True)
print(f"shot_before={nsmbu.screenshot(SHOT_BEFORE)}", flush=True)

shutil.copy2(MODIFIED, LIVE)
print(f"swapped modified into {LIVE} size={os.path.getsize(LIVE)}", flush=True)

t0 = time.monotonic()
nsmbu.soft_reload(inplace=True)
reload_s = time.monotonic() - t0
print(f"soft_reload_inplace_s={reload_s:.3f}", flush=True)

nsmbu.wait_frames(60)
after = nsmbu.wait_course(pack=PACK)
if after.scene in ("", "Boot", "Flow", "Map") and not after.course:
    raise SystemExit(f"left course after inplace pack reload: {after}")
if not after.area or not after.course:
    raise SystemExit(f"area/course cleared after inplace pack reload: {after}")
ax, ay = float(after.player["x"]), float(after.player["y"])
print(f"after=({ax:.1f},{ay:.1f}) scene={after.scene}", flush=True)
print(f"shot_after={nsmbu.screenshot(SHOT_AFTER)}", flush=True)
print(
    "ok (inplace pack reload; game left open with modified pack; stock .szs restored on script exit)",
    flush=True,
)
