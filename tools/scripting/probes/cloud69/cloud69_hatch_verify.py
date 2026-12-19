"""Verify UV-locked soft-cloud hatch at 1440 vs 720 (#69).

Boots 2x then 1x at GOAL, writes soft-body side-by-side under look/.

    timeout 420 nsmbu-agent py -s cloud69 probes/cloud69/cloud69_hatch_verify.py
"""

import hashlib
import shutil
import time
from pathlib import Path

from PIL import Image, ImageDraw, ImageEnhance

import nsmbu

from _cloud69 import BR, GOAL, SOFT, boot_scale, open_course_scale, look_dir

OUT = look_dir()
CACHE = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / nsmbu.name() / "shadercache"


def boot_shot(scale: int) -> Image.Image:
    if scale == 2:
        shutil.rmtree(CACHE, ignore_errors=True)
    open_course_scale(scale)
    nsmbu.fly_cheats()
    nsmbu.teleport(*GOAL)
    nsmbu.wait_frames(120)
    log = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / nsmbu.name() / "logs" / "nsmbu.log"
    if scale == 2:
        for _ in range(80):
            t = log.read_text() if log.is_file() else ""
            hits = [ln for ln in t.splitlines() if "cloud-composite" in ln]
            if hits:
                print(hits[-1], flush=True)
                break
            nsmbu.wait_frames(15)
    want = (1280 * scale, 720 * scale)
    path = OUT / f"hatch_{scale}x_full.png"
    im = None
    deadline = time.monotonic() + 20.0
    while time.monotonic() < deadline:
        shot = nsmbu.screenshot(str(path))
        try:
            cand = Image.open(shot).convert("RGB")
        except Exception:
            nsmbu.wait_frames(9)
            continue
        if cand.size != want:
            nsmbu.wait_frames(9)
            continue
        bright = sum(
            1 for r, g, b in cand.getdata() if r >= 220 and g >= 220 and b >= 220
        )
        im = cand
        if bright >= 40000:
            print(f"{scale}x bright={bright}", flush=True)
            break
        nsmbu.wait_frames(15)
    else:
        if im is None or im.size != want:
            raise SystemExit(f"bad size {getattr(im, 'size', None)}")
        bright = sum(
            1 for r, g, b in im.getdata() if r >= 220 and g >= 220 and b >= 220
        )
        print(f"{scale}x bright={bright} (soft clouds sparse)", flush=True)
    return im


def soft_body(im: Image.Image) -> Image.Image:
    w, h = im.size
    br = im.crop((int(BR[0] * w), int(BR[1] * h), int(BR[2] * w), int(BR[3] * h)))
    bw, bh = br.size
    return br.crop(
        (int(SOFT[0] * bw), int(SOFT[1] * bh), int(SOFT[2] * bw), int(SOFT[3] * bh))
    )


im2 = boot_shot(2)
im1 = boot_shot(1)
s1 = soft_body(im1)
s2 = soft_body(im2)
s2r = s2.resize(s1.size, Image.Resampling.LANCZOS)
s1.save(OUT / "hatch_soft_720.png")
s2.save(OUT / "hatch_soft_1440.png")
ImageEnhance.Contrast(s1).enhance(2.5).save(OUT / "hatch_soft_720_contrast.png")
ImageEnhance.Contrast(s2).enhance(2.5).save(OUT / "hatch_soft_1440_contrast.png")
side = Image.new("RGB", (s1.width * 2 + 8, s1.height), (0, 0, 0))
side.paste(s1, (0, 0))
side.paste(s2r, (s1.width + 8, 0))
draw = ImageDraw.Draw(side)
draw.text((2, 2), "720", fill=(255, 255, 0))
draw.text((s1.width + 10, 2), "1440", fill=(255, 255, 0))
side.save(OUT / "hatch_soft_side.png")
ImageEnhance.Contrast(side).enhance(2.5).save(OUT / "hatch_soft_side_contrast.png")
print(
    f"720 md5={hashlib.md5(s1.tobytes()).hexdigest()[:12]} "
    f"1440 md5={hashlib.md5(s2.tobytes()).hexdigest()[:12]}",
    flush=True,
)
print(f"wrote {OUT}/hatch_soft_side_contrast.png", flush=True)
boot_scale(2)
print("done; left open at resScale=2", flush=True)