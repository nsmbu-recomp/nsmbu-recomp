"""Open the #69 cloud-banding spot and leave the game running.

    nsmbu-agent py -s cloud69 probes/cloud69/cloud_banding_69.py

Pack 1-1 area 2 (course2.bin), entrance 0, then teleport to the
debug dump coords. Boots with Internal resolution 1440p (resScale=2)
written into the session settings.ini before launch. scripting
settings() only persists that key and does not apply it live.
Does not close the session.
"""

from pathlib import Path

from PIL import Image

import nsmbu

PACK = "1-1"
AREA = 2
ENTRANCE = 0
GOAL = (472.0, -608.0, 3000.0)
SIZE = (2560, 1440)


def out_dir():
    path = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / nsmbu.name()
    path.mkdir(parents=True, exist_ok=True)
    return path


def set_p_acorn():
    nsmbu.overlay_open("cheats")
    enable = nsmbu.overlay().find("Enable cheats")
    if enable is not None and enable.get("checked") != 1:
        nsmbu.overlay_click("Enable cheats")
        nsmbu.wait_frames(12)
    nsmbu.overlay_click("P-Acorn")
    nsmbu.wait_frames(18)
    nsmbu.overlay_close()


def shot_1440(name):
    path = out_dir() / name
    last = None
    for _ in range(12):
        written = nsmbu.screenshot(str(path), size=SIZE, timeout=15)
        last = written
        w, h = Image.open(written).size
        if (w, h) == SIZE:
            return written
        print(f"shot still {w}x{h}, wait for 2560x1440", flush=True)
        nsmbu.wait_frames(15)
    raise SystemExit(f"FAIL: screenshot stayed {Image.open(last).size}, want 2560x1440")


nsmbu.boot_settings(
    cheatsEnabled=True,
    infiniteTime=True,
    noclip=False,
    superStar=False,
    resScale=2,
    windowWidth=2560,
    windowHeight=1440,
)
try:
    nsmbu.close()
except nsmbu.GameError:
    pass

print(nsmbu.open(PACK, area=AREA, entrance=ENTRANCE), flush=True)
status = nsmbu.wait_course(pack=PACK)
nsmbu.fail_when(nsmbu.left_pack(PACK), "left pack")
print(f"ready {status}", flush=True)

nsmbu.fly_cheats()
nsmbu.teleport(*GOAL)
nsmbu.wait_frames(30)
set_p_acorn()
nsmbu.settings(noclip=False)

after = nsmbu.status()
print(f"at spot {after}", flush=True)
print(
    f"course_file={after.course_file} entrance={after.entrance} "
    f"area_no={after.area_no}",
    flush=True,
)
player = after.player or {}
px = float(player.get("x", 0))
py = float(player.get("y", 0))
if abs(px - GOAL[0]) > 8 or abs(py - GOAL[1]) > 8:
    raise SystemExit(f"FAIL: player at ({px:.1f}, {py:.1f}), want {GOAL[0]}, {GOAL[1]}")

written = shot_1440("cloud69.png")
w, h = Image.open(written).size
print(f"shot size={w}x{h}", flush=True)
print(
    "game left open on session cloud69 at 1440p; look at the sky clouds",
    flush=True,
)
