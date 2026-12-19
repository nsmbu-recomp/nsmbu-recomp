"""Probe composite 2802: solid magenta vs identity PS0 vs area-sample (#69).

    NSMBU_CLOUD69_COMPOSITE=solidmag|identity timeout 300 \\
      nsmbu-agent py -s cloud69 probes/cloud69/cloud69_composite_probe.py
"""

import os
import shutil
import time
from pathlib import Path

import numpy as np
from PIL import Image, ImageEnhance

import nsmbu

from _cloud69 import BR, GOAL, PACK, SIZE, SOFT, boot, look_dir

OUT = look_dir()
CACHE = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / nsmbu.name() / "shadercache"
LOG = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / nsmbu.name() / "logs" / "nsmbu.log"


def soft_crop(im: Image.Image) -> Image.Image:
    w, h = im.size
    br = im.crop((int(BR[0] * w), int(BR[1] * h), int(BR[2] * w), int(BR[3] * h)))
    bw, bh = br.size
    return br.crop(
        (int(SOFT[0] * bw), int(SOFT[1] * bh), int(SOFT[2] * bw), int(SOFT[3] * bh))
    )


mode = os.environ.get("NSMBU_CLOUD69_COMPOSITE", "area")
tag = mode if mode else "area"
boot()
try:
    nsmbu.close()
except nsmbu.GameError:
    pass
shutil.rmtree(CACHE, ignore_errors=True)
print(nsmbu.open(PACK, area=2, entrance=0), flush=True)
nsmbu.wait_course(pack=PACK)
nsmbu.fail_when(nsmbu.left_pack(PACK), "left pack")
nsmbu.fly_cheats()
nsmbu.teleport(*GOAL)
nsmbu.wait_frames(120)
for _ in range(120):
    t = LOG.read_text() if LOG.is_file() else ""
    hits = [ln for ln in t.splitlines() if "cloud-composite" in ln]
    if hits:
        print(hits[-1], flush=True)
        break
    nsmbu.wait_frames(15)
else:
    t = LOG.read_text() if LOG.is_file() else ""
    banding = [ln for ln in t.splitlines() if "cloud banding rewrite" in ln]
    print("no cloud-composite line; banding lines:", flush=True)
    for ln in banding[-5:]:
        print(ln, flush=True)
path = OUT / f"comp_{tag}_full.png"
im = None
deadline = time.monotonic() + 25.0
while time.monotonic() < deadline:
    shot = nsmbu.screenshot(str(path))
    try:
        cand = Image.open(shot).convert("RGB")
    except Exception:
        nsmbu.wait_frames(9)
        continue
    if cand.size != SIZE:
        nsmbu.wait_frames(9)
        continue
    if tag == "solidmag":
        soft = soft_crop(cand)
        pix = list(soft.getdata())
        mag = sum(1 for r, g, b in pix if r > 200 and b > 200 and g < 80)
        if mag < max(20, len(pix) // 5):
            nsmbu.wait_frames(12)
            continue
        print(f"solidmag soft_magenta_frac={mag/len(pix):.3f}", flush=True)
    im = cand
    break
if im is None:
    raise SystemExit("no shot")
soft = soft_crop(im)
soft.save(OUT / f"comp_{tag}_soft.png")
ImageEnhance.Contrast(soft).enhance(3.0).save(OUT / f"comp_{tag}_soft_contrast.png")
g = np.asarray(soft.convert("L"), dtype=float)
gy, gx = np.gradient(g)
score = float(np.hypot(gx, gy).mean())
print(f"mode={tag} soft_grad_mean={score:.4f} size={im.size}", flush=True)
print(f"wrote {OUT}/comp_{tag}_soft_contrast.png", flush=True)
print("done; left open at resScale=2", flush=True)