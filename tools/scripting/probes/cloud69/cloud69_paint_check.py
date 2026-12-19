"""Boot cloud69 at GOAL after a soft-cloud rewrite (#69). Leave open for TV check.

Default: 4K (resScale=3). Override with NSMBU_CLOUD69_SCALE=2 for 1440p.

    timeout 300 nsmbu-agent py -s cloud69 probes/cloud69/cloud69_paint_check.py
"""

import os
import shutil
import time
from pathlib import Path

from PIL import Image

import nsmbu

from _cloud69 import GOAL, PACK, boot_scale, look_dir

CACHE = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / nsmbu.name() / "shadercache"
LOG = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / nsmbu.name() / "logs" / "nsmbu.log"
OUT = look_dir()


def scale() -> int:
    raw = os.environ.get("NSMBU_CLOUD69_SCALE", "3")
    try:
        v = int(raw)
    except ValueError:
        v = 3
    return 3 if v < 1 else v

s = scale()
want = (1280 * s, 720 * s)
boot_scale(s)
try:
    nsmbu.close()
except nsmbu.GameError:
    pass
shutil.rmtree(CACHE, ignore_errors=True)
print(f"boot resScale={s} window={want[0]}x{want[1]}", flush=True)
print(nsmbu.open(PACK, area=2, entrance=0), flush=True)
nsmbu.wait_course(pack=PACK)
nsmbu.fail_when(nsmbu.left_pack(PACK), "left pack")
nsmbu.fly_cheats()
nsmbu.teleport(*GOAL)
nsmbu.wait_frames(120)
disabled = os.environ.get("NSMBU_CLOUD69_DISABLE") == "1"
for _ in range(120):
    t = LOG.read_text() if LOG.is_file() else ""
    hits = [ln for ln in t.splitlines() if "cloud-lod" in ln or "probe-magenta" in ln]
    if hits:
        print(hits[-1], flush=True)
        break
    if disabled and "pixel shader" in t and "49A7" in t:
        print("DISABLE=1 (no cloud-lod rewrite expected)", flush=True)
        break
    nsmbu.wait_frames(15)
else:
    if not disabled:
        raise SystemExit("no cloud-lod / probe rewrite in log")
    print("DISABLE=1; continuing without rewrite log", flush=True)
path = OUT / f"paint_cloud_lod_{s}x.png"
deadline = time.monotonic() + 25.0
while time.monotonic() < deadline:
    shot = nsmbu.screenshot(str(path))
    try:
        im = Image.open(shot).convert("RGB")
    except Exception:
        nsmbu.wait_frames(9)
        continue
    if im.size != want:
        nsmbu.wait_frames(12)
        continue
    bright = sum(1 for r, g, b in im.getdata() if r >= 220 and g >= 220 and b >= 220)
    if bright >= 40000:
        print(f"bright={bright} size={im.size}", flush=True)
        break
    nsmbu.wait_frames(15)
print(f"wrote {path}", flush=True)
print("LOOK AT THE TV: grad mode (textureGrad from sem3 + bias). Check hatch vs mush.", flush=True)
print(f"left open at resScale={s}", flush=True)