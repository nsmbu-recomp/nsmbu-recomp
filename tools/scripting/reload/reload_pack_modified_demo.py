"""Demo Phase 1 reload with 1-1-modifed.szs swapped over 1-1.szs.

Opens stock 1-1, swaps the pack on disk (original backed up), reload_pack,
screenshots before/after, then restores the original .szs.

    nsmbu-agent py -s reloadmod reload/reload_pack_modified_demo.py
"""
import atexit
import os
import shutil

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
SHOT_BEFORE = "/tmp/nsmbu-recomp/reload-mod-before.png"
SHOT_AFTER = "/tmp/nsmbu-recomp/reload-mod-after.png"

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
print(f"live={LIVE} size={os.path.getsize(LIVE)}", flush=True)

print(nsmbu.open(PACK), flush=True)
before = nsmbu.wait_course(pack=PACK)
nsmbu.wait_frames(180)
before = nsmbu.status()
bx, by = float(before.player["x"]), float(before.player["y"])
print(f"before=({bx:.1f},{by:.1f}) scene={before.scene}", flush=True)
print(f"shot_before={nsmbu.screenshot(SHOT_BEFORE)}", flush=True)

shutil.copy2(MODIFIED, LIVE)
print(f"swapped modified into {LIVE} size={os.path.getsize(LIVE)}", flush=True)

nsmbu.reload_pack(timeout=180)
after = nsmbu.wait_course(pack=PACK)
nsmbu.wait_frames(180)
after = nsmbu.status()
ax, ay = float(after.player["x"]), float(after.player["y"])
print(f"after=({ax:.1f},{ay:.1f}) scene={after.scene}", flush=True)
print(f"shot_after={nsmbu.screenshot(SHOT_AFTER)}", flush=True)

nsmbu.close()
restore_original()
print("ok", flush=True)
