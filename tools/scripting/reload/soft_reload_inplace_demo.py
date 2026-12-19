"""Demo Phase 2b soft_reload(inplace=True): stay in 1-1, no world-map leave.

Screenshots before/after and prints reload wall time.

    nsmbu-agent py -s softreload2b reload/soft_reload_inplace_demo.py
"""
import time

import nsmbu

PACK = "1-1"
SHOT_BEFORE = "/tmp/nsmbu-recomp/soft-reload-inplace-before.png"
SHOT_AFTER = "/tmp/nsmbu-recomp/soft-reload-inplace-after.png"

print(nsmbu.open(PACK), flush=True)
before = nsmbu.wait_course(pack=PACK)
print(
    f"before scene={before.scene} pack={before.pack} "
    f"player=({float(before.player['x']):.0f},{float(before.player['y']):.0f})",
    flush=True,
)
print(f"shot_before={nsmbu.screenshot(SHOT_BEFORE)}", flush=True)

t0 = time.monotonic()
nsmbu.soft_reload(inplace=True)
reload_s = time.monotonic() - t0

nsmbu.wait_frames(21)
after = nsmbu.wait_course(pack=PACK)
print(
    f"after scene={after.scene} pack={after.pack} "
    f"area={after.area} course={after.course} "
    f"player=({float(after.player['x']):.0f},{float(after.player['y']):.0f})",
    flush=True,
)
print(f"inplace_reload_ms={reload_s * 1000:.0f}", flush=True)
print(f"shot_after={nsmbu.screenshot(SHOT_AFTER)}", flush=True)

if after.scene in ("", "Boot", "Flow"):
    raise SystemExit(f"left course during inplace reload: {after}")
if not after.area or not after.course:
    raise SystemExit(f"area/course cleared: {after}")
if after.pack != PACK:
    raise SystemExit(f"pack changed: {after.pack}")

print("ok (game left open)", flush=True)
