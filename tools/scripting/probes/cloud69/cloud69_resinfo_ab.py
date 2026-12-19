"""A/B #69 soft-cloud: guest RESINFO vs host textureSize (NSMBU_RESINFO_HOST=1).

    nsmbu-agent py -s cloud69 probes/cloud69/cloud69_resinfo_ab.py [guest|host]

Boots at resScale=2. Closes before open so env changes apply. Leaves game running.
"""

import hashlib
import os
import sys
import time
from pathlib import Path

import numpy as np
from PIL import Image, ImageEnhance

# Ensure env is set before nsmbu launches the binary.
MODE = sys.argv[1] if len(sys.argv) > 1 else "guest"
if MODE == "host":
    os.environ["NSMBU_RESINFO_HOST"] = "1"
else:
    os.environ.pop("NSMBU_RESINFO_HOST", None)

import nsmbu

from _cloud69 import PACK, SIZE, TIGHT, fly_to_goal, open_course, out_dir

OUT = out_dir()


def resinfo_shot(tag: str) -> Path:
    path = OUT / f"resinfo_{tag}_{int(time.time())}.png"
    written = nsmbu.screenshot(str(path), size=SIZE, timeout=15)
    im = Image.open(written).convert("RGB")
    crop = im.crop(TIGHT)
    crop.save(OUT / f"resinfo_{tag}_br.png")
    ImageEnhance.Contrast(crop).enhance(2.5).save(OUT / f"resinfo_{tag}_br_contrast.png")
    print(f"{tag} md5={hashlib.md5(crop.tobytes()).hexdigest()} size={im.size}", flush=True)
    return OUT / f"resinfo_{tag}_br.png"


def cloud_hf(path: Path) -> float:
    arr = np.asarray(Image.open(path).convert("RGB")).astype(np.float32)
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
    return float(lap[m].mean()) if m.any() else 0.0


try:
    nsmbu.close()
except Exception:
    pass

print(f"mode={MODE} NSMBU_RESINFO_HOST={os.environ.get('NSMBU_RESINFO_HOST')}", flush=True)
open_course()
fly_to_goal()
nsmbu.settings(noclip=False)
nsmbu.wait_frames(18)
br = resinfo_shot(MODE)
print(f"cloud HF {MODE}", cloud_hf(br), flush=True)
nsmbu.fail_when(nsmbu.left_pack(PACK), "left pack")
print("done", flush=True)