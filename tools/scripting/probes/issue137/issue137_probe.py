"""Capture 1-1 overworld and later areas for issue 137.

    nsmbu-agent py -s issue137 probes/issue137/issue137_probe.py

Opens Acorn Plains Way, waits until Mario is standing, then screenshots
the start, a noclip fly past the first pipes, and each extra course file.
Leaves the session open so a later run can attach with the same -s.
"""

import os
from pathlib import Path

import nsmbu

OUT = Path(os.environ.get("NSMBU_ISSUE137_OUT", "/tmp/nsmbu-recomp/issue137"))
TAG = os.environ.get("NSMBU_ISSUE137_TAG", "default")


def status_detail(st):
    return (
        f"area={st.area} area_no={st.area_no} course={st.course} "
        f"course_file={st.course_file} entrance={st.entrance} "
        f"node_name={st.node_name}"
    )


def shot(name):
    path = OUT / f"{TAG}-{name}.png"
    print(nsmbu.screenshot(str(path)), flush=True)
    st = nsmbu.status()
    print(st, flush=True)
    print(status_detail(st), flush=True)


def actors():
    text = nsmbu.actors(limit=48, radius=2000)
    print(text, flush=True)
    return text


OUT.mkdir(parents=True, exist_ok=True)
nsmbu.clear_boot_cheats()
try:
    print(nsmbu.open("1-1"), flush=True)
except nsmbu.GameError as err:
    if "already open" not in str(err):
        raise
    print(nsmbu.open(), flush=True)
nsmbu.wait_course(pack="1-1")
shot("start")
actors()

nsmbu.fly_cheats()
nsmbu.stick(1, 0, frames=180)
nsmbu.wait_step(180)
shot("fly-right")
actors()
nsmbu.stick(1, 0, frames=180)
nsmbu.wait_step(180)
shot("fly-far")
actors()

for area in (2, 3, 4):
    try:
        print(nsmbu.goto("1-1", area=area, entrance=0), flush=True)
        nsmbu.wait_course(pack="1-1")
        shot(f"area{area}")
        actors()
    except nsmbu.GameError as err:
        print(f"area {area} failed: {err}", flush=True)

print(nsmbu.log(tag="gfx", lines=40), flush=True)
print(nsmbu.log(tag="boot", lines=5), flush=True)