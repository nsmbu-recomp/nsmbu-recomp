"""Reproduce the issue 137 texture corruption under forced memory trims.

    nsmbu-agent py -s issue137 probes/issue137/issue137_trim.py

Sets NSMBU_TEST_TRIM=1 so every frame takes a full memory trim, then walks
the course -> map -> course transitions where textures idle out and are
restored. On a build with the eviction-restore bug the map and course
screenshots after the transitions show wrong or missing textures.
Screenshots land under NSMBU_ISSUE137_OUT with the NSMBU_ISSUE137_TAG prefix.
"""

import os
from pathlib import Path

import nsmbu

os.environ["NSMBU_TEST_TRIM"] = "1"

OUT = Path(os.environ.get("NSMBU_ISSUE137_OUT", "/tmp/nsmbu-recomp/issue137"))
TAG = os.environ.get("NSMBU_ISSUE137_TAG", "trim")


def status_detail(st):
    return (
        f"area={st.area} area_no={st.area_no} course={st.course} "
        f"course_file={st.course_file} entrance={st.entrance} "
        f"node_name={st.node_name} scene={st.scene}"
    )


def shot(name):
    path = OUT / f"{TAG}-{name}.png"
    print(nsmbu.screenshot(str(path)), flush=True)
    st = nsmbu.status()
    print(st, flush=True)
    print(status_detail(st), flush=True)


def wait_course_settled():
    nsmbu.wait_course(pack="1-1")
    # Let forced per-frame trims settle before capture.
    nsmbu.wait_frames(300)


def wait_map_settled():
    nsmbu.wait_map()
    nsmbu.wait_frames(150)


OUT.mkdir(parents=True, exist_ok=True)
try:
    print(nsmbu.open("1-1"), flush=True)
except nsmbu.GameError as err:
    if "already open" not in str(err):
        raise
    print(nsmbu.open(), flush=True)
wait_course_settled()
shot("course-first")

print(nsmbu.leave(), flush=True)
wait_map_settled()
shot("map-after-course")

print(nsmbu.goto("1-1"), flush=True)
wait_course_settled()
shot("course-after-map")

print(nsmbu.log(tag="vulkan", lines=60), flush=True)
print(nsmbu.log(tag="boot", lines=5), flush=True)