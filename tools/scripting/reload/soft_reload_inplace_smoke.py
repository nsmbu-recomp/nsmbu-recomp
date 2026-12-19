"""Phase 2b soft_reload(inplace=True): keep CourseTask and reparse course bins.

    nsmbu-agent py -s softreload2b reload/soft_reload_inplace_smoke.py
"""
import nsmbu

PACK = "1-1"
SHOT = "/tmp/nsmbu-recomp/soft-reload-inplace-after.png"

print(nsmbu.open(PACK), flush=True)
before = nsmbu.wait_course(pack=PACK)
bx, by, bz = (
    float(before.player["x"]),
    float(before.player["y"]),
    float(before.player["z"]),
)
print(f"before=({bx:.1f},{by:.1f},{bz:.1f}) scene={before.scene}", flush=True)

nsmbu.soft_reload(inplace=True)
nsmbu.wait_frames(30)
status = nsmbu.wait_course(pack=PACK)
print(f"after={status} area={status.area} course={status.course}", flush=True)

if status.scene in ("", "Boot", "Flow"):
    raise SystemExit(f"lost course after inplace soft_reload: {status}")
if not status.area or not status.course:
    raise SystemExit(f"area/course cleared after inplace soft_reload: {status}")
if not status.player:
    raise SystemExit(f"no player after inplace soft_reload: {status}")

ax, ay, az = (
    float(status.player["x"]),
    float(status.player["y"]),
    float(status.player["z"]),
)
print(f"pose=({ax:.1f},{ay:.1f},{az:.1f})", flush=True)
print(f"shot={nsmbu.screenshot(SHOT)}", flush=True)
nsmbu.close()
print("ok", flush=True)
