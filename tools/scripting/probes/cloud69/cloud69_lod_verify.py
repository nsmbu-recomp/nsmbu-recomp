"""Verify soft-cloud LOD bias at resScale=2 for #69. Leaves the game open.

    nsmbu-agent py -s cloud69 probes/cloud69/cloud69_lod_verify.py
"""

import hashlib

import numpy as np
from PIL import Image, ImageEnhance

import nsmbu

from _cloud69 import PACK, TIGHT, fly_to_goal, open_course, out_dir, shot, stamp

OUT = out_dir()
open_course()
fly_to_goal()
nsmbu.settings(noclip=False)
nsmbu.wait_frames(18)

written = shot(stamp("lod"))
im = Image.open(written).convert("RGB")
crop = im.crop(TIGHT)
crop.save(OUT / "lod_br.png")
ImageEnhance.Contrast(crop).enhance(2.5).save(OUT / "lod_br_contrast.png")
arr = np.asarray(crop).astype(np.float32)
r, g, b = arr[:, :, 0], arr[:, :, 1], arr[:, :, 2]
cloud = (r > 180) & (g > 200) & (b > 220) & (r + g + b > 620)
lum = 0.2126 * r + 0.7152 * g + 0.0722 * b
lap = np.abs(
    lum[1:-1, 1:-1] * 4
    - lum[1:-1, :-2]
    - lum[1:-1, 2:]
    - lum[:-2, 1:-1]
    - lum[2:, 1:-1]
)
m = cloud[1:-1, 1:-1]
hf = float(lap[m].mean()) if m.any() else 0.0
print(
    f"md5={hashlib.md5(crop.tobytes()).hexdigest()} cloud_hf={hf:.4f} size={im.size}",
    flush=True,
)
nsmbu.fail_when(nsmbu.left_pack(PACK), "left pack")
print("done", flush=True)