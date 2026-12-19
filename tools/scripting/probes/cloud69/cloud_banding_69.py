"""Open the #69 cloud-banding spot and leave the game running.

    nsmbu-agent py -s cloud69 probes/cloud69/cloud_banding_69.py

Pack 1-1 area 2 (course2.bin), entrance 0, then teleport to the
debug dump coords. Boots with Internal resolution 1440p (resScale=2)
written into the session settings.ini before launch — scripting
settings() only persists that key and does not apply it live.
Does not close the nsmbu.
"""

from PIL import Image

import nsmbu
from _cloud69 import fly_to_goal, open_course, set_p_acorn, shot

open_course()
fly_to_goal()
set_p_acorn()
nsmbu.settings(noclip=False)

after = nsmbu.status()
print(f"at spot {after}", flush=True)
print(
    f"course_file={after.course_file} entrance={after.entrance} "
    f"area_no={after.area_no}",
    flush=True,
)
written = shot("cloud69.png")
w, h = Image.open(written).size
print(f"shot size={w}x{h}", flush=True)
print(
    "game left open on session cloud69 at 1440p; look at the sky clouds",
    flush=True,
)