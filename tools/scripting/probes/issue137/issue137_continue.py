"""Attach to the issue 137 probe and capture play after the course card.

    nsmbu-agent py -s issue137 probes/issue137/issue137_continue.py
"""

import os
from pathlib import Path

import nsmbu

OUT = Path(os.environ.get("NSMBU_ISSUE137_OUT", "/tmp/nsmbu-recomp/issue137"))
TAG = os.environ.get("NSMBU_ISSUE137_TAG", "default")


def status_detail(st):
    return (
        f"scene={st.scene} area={st.area} area_no={st.area_no} "
        f"course={st.course} course_file={st.course_file} "
        f"entrance={st.entrance} node_name={st.node_name}"
    )


def shot(name):
    path = OUT / f"{TAG}-{name}.png"
    print(nsmbu.screenshot(str(path)), flush=True)
    st = nsmbu.status()
    print(st, flush=True)
    print(status_detail(st), flush=True)


def wait_play(timeout=90):
    def ready(st):
        if st.scene != "CourseTask" or not st.area or not st.player:
            return False
        return True

    st = nsmbu.wait(ready, timeout=timeout)
    print(status_detail(st), flush=True)
    return st


def goto_retry(area):
    deadline_step = int(nsmbu.status().step) + 60 * 30
    while True:
        try:
            print(nsmbu.goto("1-1", area=area, entrance=0), flush=True)
            return
        except nsmbu.GameError as err:
            if not str(err).startswith("scene busy"):
                raise
            if int(nsmbu.status().step) >= deadline_step:
                raise
            nsmbu.wait_frames(8)


OUT.mkdir(parents=True, exist_ok=True)
print(nsmbu.open(), flush=True)
wait_play()
nsmbu.wait_frames(30)
shot("play")
print(nsmbu.actors(limit=64, radius=4000), flush=True)

nsmbu.fly_cheats()
nsmbu.stick(1, 0, frames=240)
nsmbu.wait_step(240)
nsmbu.wait_frames(15)
shot("after-fly")
print(nsmbu.actors(limit=64, radius=4000), flush=True)

for area in (2, 3, 4):
    try:
        goto_retry(area)
        wait_play()
        nsmbu.wait_frames(30)
        shot(f"area{area}")
        print(nsmbu.actors(limit=64, radius=4000), flush=True)
    except nsmbu.GameError as err:
        print(f"area {area} failed: {err}", flush=True)

print(nsmbu.log(tag="gfx", lines=30), flush=True)