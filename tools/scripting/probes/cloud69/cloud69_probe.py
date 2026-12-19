"""Minimal cloud69 boot for #69 shader isolation. No overlay / form change.

    nsmbu-agent py -s cloud69 probes/cloud69/cloud69_probe.py
"""

import nsmbu

from _cloud69 import AREA, ENTRANCE, GOAL, PACK, stamp, shot

nsmbu.boot_settings(
    cheatsEnabled=True,
    infiniteTime=True,
    noclip=True,
    superStar=False,
    resScale=2,
    windowWidth=2560,
    windowHeight=1440,
)
try:
    nsmbu.status()
except nsmbu.GameError:
    print(nsmbu.open(PACK, area=AREA, entrance=ENTRANCE), flush=True)
    nsmbu.wait_course(pack=PACK)
    nsmbu.fail_when(nsmbu.left_pack(PACK), "left pack")
nsmbu.fly_cheats()
nsmbu.teleport(*GOAL)
nsmbu.wait_frames(30)
st = nsmbu.status()
print("at", st, flush=True)
written = shot(stamp("probe"))
print("shot", written, flush=True)