"""A/B the #69 BR crop at resScale 1 vs 2 without closing mid-shot.

    nsmbu-agent py -s cloud69 probes/cloud69/cloud69_ab_res.py

Writes settings, relaunches via close+open, captures BR crops.
"""
import hashlib
import time

from PIL import Image, ImageEnhance
import numpy as np

import nsmbu

from _cloud69 import GOAL, PACK, boot_scale, open_course_scale, out_dir

OUT = out_dir()


def boot(scale: int):
    boot_scale(scale)
    open_course_scale(scale)
    nsmbu.fly_cheats()
    nsmbu.teleport(*GOAL)
    nsmbu.wait_frames(48)
    want = (1280 * scale, 720 * scale)
    path = OUT / f"ab_clean_{scale}x_{int(time.time())}.png"
    written = nsmbu.screenshot(str(path), size=want, timeout=15)
    im = Image.open(written).convert("RGB")
    w, h = im.size
    box = (int(0.55 * w), int(0.45 * h), int(0.95 * w), int(0.92 * h))
    crop = im.crop(box)
    crop.save(OUT / f"ab_clean_br_{scale}x.png")
    ImageEnhance.Contrast(crop).enhance(2.5).save(OUT / f"ab_clean_br_{scale}x_contrast.png")
    a = np.asarray(crop).astype(float)
    left = a[:, : a.shape[1] // 2]
    b = left[:, :, 2].mean(1)
    print(
        f"scale={scale} size={im.size} br={crop.size} "
        f"Bstd={b.std():.2f} maxjump={np.abs(np.diff(b)).max():.2f} "
        f"md5={hashlib.md5(crop.tobytes()).hexdigest()[:12]}",
        flush=True,
    )
    return crop


boot(1)
boot(2)
boot_scale(2)
print("done; left on 2x", flush=True)