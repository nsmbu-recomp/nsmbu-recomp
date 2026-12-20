"""Leave 1-1, restore Mario's pose, then reload the live course in place.

    nsmbu-agent py -s reload reload/reload_smoke.py

Phase 1 is `nsmbu.reload_pack()`.
Phase 2a is `nsmbu.soft_reload()`.
Phase 2b is `nsmbu.soft_reload(inplace=True)`.
This smoke does not edit the pack on disk.
The Mods reload checks cover a changed pack.
"""
import os

import nsmbu

PACK = "1-1"
OUT = "/tmp/nsmbu-recomp"


def fail(message):
    raise SystemExit(message)


def pose(status):
    player = status.player or {}
    if not player:
        fail(f"no player: {status}")
    return float(player["x"]), float(player["y"]), float(player["z"])


os.makedirs(OUT, exist_ok=True)
print(nsmbu.open(PACK), flush=True)
before = nsmbu.wait_course(pack=PACK)
nsmbu.wait_frames(90)
before = nsmbu.status()
print(
    f"before pack={before.pack} course_file={before.course_file} "
    f"entrance={before.entrance} pose={pose(before)}",
    flush=True,
)
print(f"shot_before={nsmbu.screenshot(os.path.join(OUT, 'reload-before.png'))}", flush=True)

nsmbu.reload_pack(timeout=180)
after_pack = nsmbu.wait_course(pack=PACK)
print(f"reload_pack={after_pack} area={after_pack.area} course={after_pack.course}", flush=True)
if after_pack.pack != PACK:
    fail(f"pack after reload: {after_pack.pack!r}")
if not after_pack.area or not after_pack.course:
    fail("course not live after reload_pack")

bx, by, bz = pose(after_pack)
nsmbu.soft_reload(timeout=180)
after_soft = nsmbu.wait_course(pack=PACK)
ax, ay, az = pose(after_soft)
print(f"soft_reload before=({bx:.1f},{by:.1f},{bz:.1f}) after=({ax:.1f},{ay:.1f},{az:.1f})", flush=True)
if abs(ax - bx) > 32 or abs(ay - by) > 32:
    fail(f"pose not restored: before=({bx},{by}) after=({ax},{ay})")

nsmbu.soft_reload(inplace=True)
nsmbu.wait_frames(30)
after_inplace = nsmbu.wait_course(pack=PACK)
print(
    f"inplace={after_inplace} area={after_inplace.area} course={after_inplace.course}",
    flush=True,
)
if after_inplace.scene in ("", "Boot", "Flow"):
    fail(f"lost course after inplace soft_reload: {after_inplace}")
if not after_inplace.area or not after_inplace.course:
    fail(f"area/course cleared after inplace soft_reload: {after_inplace}")
if not after_inplace.player:
    fail(f"no player after inplace soft_reload: {after_inplace}")

print(f"shot_after={nsmbu.screenshot(os.path.join(OUT, 'reload-after.png'))}", flush=True)
nsmbu.close()
print("ok", flush=True)
