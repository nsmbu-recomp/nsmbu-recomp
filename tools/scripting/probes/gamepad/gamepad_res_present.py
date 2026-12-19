"""Present the GamePad-only window at 720p and 1440p.

    nsmbu-agent py -s gpres probes/gamepad/gamepad_res_present.py

Boots GamePad only at 720p and dumps the presented window.
Then boots at 1440p and dumps it again.
The GamePad scan must be 854x480 then 1708x960.
The check fails when the presented GamePad picture stays at the 720p scan.
"""

import os
import sys
import time

from PIL import Image, ImageFilter, ImageStat

import nsmbu
import tmpdir

REPRO = os.path.join(nsmbu.ROOT, "tools", "scripting", "repro")
if REPRO not in sys.path:
    sys.path.insert(0, REPRO)

from _gamepad import open_game, shot

OUT = tmpdir.path("gamepad-res")
CAPTURE_FRAME = 2400


def edge_score(path):
    im = Image.open(path).convert("L")
    edges = im.filter(ImageFilter.FIND_EDGES)
    return ImageStat.Stat(edges).mean[0]


def wait_capture(path, timeout=50):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        status = nsmbu.status()
        print(status, flush=True)
        if os.path.isfile(path) and os.path.getsize(path) > 0:
            return status
        nsmbu.wait_frames(24)
    raise SystemExit(f"missing present capture {path}")


def boot_dump(tag, res_scale, present_path):
    if os.path.isfile(present_path):
        os.remove(present_path)
    nsmbu.boot_settings(
        drcMode="gamepad",
        resScale=str(res_scale),
        audioMute="1",
        fxaa="1",
    )
    os.environ["NSMBU_DRC_MODE"] = "gamepad"
    os.environ["NSMBU_PRESENT_CAPTURE_FRAME"] = str(CAPTURE_FRAME)
    os.environ["NSMBU_PRESENT_CAPTURE_PATH"] = present_path
    open_game()
    wait_capture(present_path)
    nsmbu.wait_frames(24)
    drc_path, drc_im = shot(OUT, f"{tag}-drc.png", True, ahead=None)
    tv_path, tv_im = shot(OUT, f"{tag}-tv.png", False, ahead=None)
    drc_size = drc_im.size
    tv_size = tv_im.size
    present = Image.open(present_path)
    print(
        f"present {present_path} {present.size[0]}x{present.size[1]} edge={edge_score(present_path):.2f}",
        flush=True,
    )
    nsmbu.close()
    return drc_size, tv_size, present.size, edge_score(present_path)


os.makedirs(OUT, exist_ok=True)
drc1, tv1, present1, edge1 = boot_dump("present-1x", 1, os.path.join(OUT, "present-1x.png"))
drc2, tv2, present2, edge2 = boot_dump("present-2x", 2, os.path.join(OUT, "present-2x.png"))
if drc1 != (854, 480) or tv1 != (1280, 720):
    raise SystemExit(f"720p scans TV {tv1} GamePad {drc1}")
if drc2 != (1708, 960) or tv2 != (2560, 1440):
    raise SystemExit(f"1440p scans TV {tv2} GamePad {drc2}")
if present1 != present2:
    raise SystemExit(f"present size changed {present1} -> {present2}")
if edge2 <= edge1:
    raise SystemExit(f"1440p GamePad present stayed as soft as 720p ({edge1:.2f} -> {edge2:.2f})")
print("GamePad scan and present dumps follow Internal resolution", flush=True)