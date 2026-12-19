"""Phase 2a soft_reload: leave/re-enter 1-1 and restore Mario's pose.

    nsmbu-agent py -s softreload reload/soft_reload_smoke.py
"""
import nsmbu

PACK = "1-1"
SHOT = "/tmp/nsmbu-recomp/soft-reload-after.png"

print(nsmbu.open(PACK), flush=True)
before = nsmbu.wait_course(pack=PACK)
bx, by, bz = (
    float(before.player["x"]),
    float(before.player["y"]),
    float(before.player["z"]),
)
print(f"before=({bx:.1f},{by:.1f},{bz:.1f})", flush=True)

nsmbu.soft_reload(timeout=180)
after = nsmbu.wait_course(pack=PACK)
ax, ay, az = (
    float(after.player["x"]),
    float(after.player["y"]),
    float(after.player["z"]),
)
print(f"after=({ax:.1f},{ay:.1f},{az:.1f})", flush=True)
if abs(ax - bx) > 32 or abs(ay - by) > 32:
    raise SystemExit(f"pose not restored: before=({bx},{by}) after=({ax},{ay})")

print(f"shot={nsmbu.screenshot(SHOT)}", flush=True)
nsmbu.close()
print("ok", flush=True)
