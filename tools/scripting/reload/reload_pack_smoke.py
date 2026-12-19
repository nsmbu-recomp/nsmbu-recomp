"""Leave 1-1 and re-enter with nsmbu.reload_pack (Phase 1 hot reload).

    nsmbu-agent py -s reload reload/reload_pack_smoke.py

Does not edit the .szs on disk.
It only proves leave + re-enter restores a live course.
"""
import nsmbu

PACK = "1-1"
SHOT_BEFORE = "/tmp/nsmbu-recomp/reload-before.png"
SHOT_AFTER = "/tmp/nsmbu-recomp/reload-after.png"

print(nsmbu.open(PACK), flush=True)
before = nsmbu.wait_course(pack=PACK)
print(
    f"before pack={before.pack} course_file={before.course_file} "
    f"entrance={before.entrance}",
    flush=True,
)
print(f"shot_before={nsmbu.screenshot(SHOT_BEFORE)}", flush=True)

nsmbu.reload_pack(timeout=180)
after = nsmbu.wait_course(pack=PACK)
print(f"after={after} area={after.area} course={after.course}", flush=True)
if after.pack != PACK:
    raise SystemExit(f"pack after reload: {after.pack!r}")
if not after.area or not after.course:
    raise SystemExit("course not live after reload")

print(f"shot_after={nsmbu.screenshot(SHOT_AFTER)}", flush=True)
nsmbu.close()
print("ok", flush=True)
