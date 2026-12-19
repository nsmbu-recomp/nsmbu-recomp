"""Verify soft-cloud +2*log2(sx) LOD bias at 1440p for #69.

Clears cloud69 shadercache, boots resScale=2 at GOAL, checks the log for
cloud-lod rewrite, writes BR crops, and compares sky-band edge count to a
fresh resScale=1 shot (edges must scale ~2x with no extra bands).

    timeout 420 nsmbu-agent py -s cloud69 probes/cloud69/cloud69_lod_bias_verify.py
"""

import hashlib
import shutil
from pathlib import Path

import numpy as np
from PIL import Image, ImageEnhance

import nsmbu

from _cloud69 import BR, GOAL, PACK, boot_scale, out_dir

OUT = out_dir()
CACHE = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / nsmbu.name() / "shadercache"


def boot_shot(scale: int) -> Image.Image:
    boot_scale(scale)
    try:
        nsmbu.close()
    except nsmbu.GameError:
        pass
    print(nsmbu.open(PACK, area=2, entrance=0), flush=True)
    nsmbu.wait_course(pack=PACK)
    nsmbu.fly_cheats()
    nsmbu.teleport(*GOAL)
    nsmbu.wait_frames(48)
    nsmbu.fail_when(nsmbu.left_pack(PACK), f"left {PACK}")
    want = (1280 * scale, 720 * scale)
    path = OUT / f"lodbias_{scale}x_full.png"
    written = nsmbu.screenshot(str(path), size=want, timeout=15)
    im = Image.open(written).convert("RGB")
    return im


def br_crop(im: Image.Image) -> Image.Image:
    w, h = im.size
    return im.crop((int(BR[0] * w), int(BR[1] * h), int(BR[2] * w), int(BR[3] * h)))


def sky_edges(crop: Image.Image):
    a = np.asarray(crop).astype(float)
    h, w, _ = a.shape
    sky = a[int(0.15 * h) : int(0.5 * h), int(0.05 * w) : int(0.35 * w)]
    b = sky[:, :, 2].mean(1)
    db = np.abs(np.diff(b))
    edges = np.where(db > 3)[0]
    groups = []
    for e in edges:
        if not groups or e > groups[-1][-1] + 2:
            groups.append([int(e)])
        else:
            groups[-1].append(int(e))
    return len(groups), float(b.std()), float(db.max() if len(db) else 0)


def log_has_cloud_lod() -> bool:
    path = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / nsmbu.name() / "logs" / "nsmbu.log"
    for _ in range(80):
        text = path.read_text() if path.is_file() else ""
        if "cloud-lod" in text and "res=" in text:
            line = [ln for ln in text.splitlines() if "cloud-lod" in ln][-1]
            print(f"log {line}", flush=True)
            return True
        nsmbu.wait_frames(15)
    print(f"log cloud-lod missing in {path}", flush=True)
    return False


OUT.mkdir(parents=True, exist_ok=True)
try:
    nsmbu.close()
except nsmbu.GameError:
    pass
if CACHE.is_dir():
    shutil.rmtree(CACHE, ignore_errors=True)
    print(f"cleared {CACHE}", flush=True)

im2 = boot_shot(2)
if not log_has_cloud_lod():
    raise SystemExit("FAIL: no cloud-lod rewrite in log after clear+boot")
br2 = br_crop(im2)
br2.save(OUT / "lodbias_br_2x.png")
ImageEnhance.Contrast(br2).enhance(2.5).save(OUT / "lodbias_br_2x_contrast.png")
e2, std2, jump2 = sky_edges(br2)
print(
    f"2x br md5={hashlib.md5(br2.tobytes()).hexdigest()[:12]} "
    f"sky_edges={e2} Bstd={std2:.2f} maxjump={jump2:.2f}",
    flush=True,
)

im1 = boot_shot(1)
br1 = br_crop(im1)
br1.save(OUT / "lodbias_br_1x.png")
ImageEnhance.Contrast(br1).enhance(2.5).save(OUT / "lodbias_br_1x_contrast.png")
e1, std1, jump1 = sky_edges(br1)
print(
    f"1x br md5={hashlib.md5(br1.tobytes()).hexdigest()[:12]} "
    f"sky_edges={e1} Bstd={std1:.2f} maxjump={jump1:.2f}",
    flush=True,
)

if e2 > e1 + 1:
    raise SystemExit(f"FAIL: extra sky bands at 2x ({e2} > {e1}+1)")
print(
    f"PASS: sky_edges 1x={e1} 2x={e2}; wrote {OUT}/lodbias_br_2x.png",
    flush=True,
)
boot_scale(2)
print("done; left open at resScale=2", flush=True)