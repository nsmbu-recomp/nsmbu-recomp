"""Magenta-probe pack hashes that paint the soft-cloud hatch ROI (#69).

    nsmbu-agent py -s cloud69 probes/cloud69/cloud69_hash_bisect.py

Env (set before open; clear shadercache):
  NSMBU_CLOUD69_PROBE_PS=1           tint every PS except AA 50e29e89
  NSMBU_CLOUD69_PROBE_HASH=hex,hex   tint only those bases

Writes look/bisect_* under .tmp/game-verify/cloud69/look/ and prints soft mag_frac.
Leaves session cloud69 open at resScale=2.
"""
from __future__ import annotations

import os
import shutil
import time
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageEnhance

import nsmbu

from _cloud69 import AREA, BR, ENTRANCE, GOAL, PACK, SIZE, SOFT, boot, look_dir

OUT = look_dir()
CACHE = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / nsmbu.name() / "shadercache"
LOG = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / nsmbu.name() / "logs" / "nsmbu.log"


def soft_body(im: Image.Image) -> Image.Image:
    w, h = im.size
    br = im.crop((int(BR[0] * w), int(BR[1] * h), int(BR[2] * w), int(BR[3] * h)))
    bw, bh = br.size
    return br.crop(
        (int(SOFT[0] * bw), int(SOFT[1] * bh), int(SOFT[2] * bw), int(SOFT[3] * bh))
    )


def mag_frac(im: Image.Image) -> float:
    a = np.asarray(im.convert("RGB"))
    return float(((a[:, :, 0] > 100) & (a[:, :, 1] < 80) & (a[:, :, 2] > 100)).mean())


def probe_boot(tag: str) -> tuple[float, Path]:
    try:
        nsmbu.close()
    except Exception:
        pass
    shutil.rmtree(CACHE, ignore_errors=True)
    boot()
    print(
        "boot",
        tag,
        {k: v for k, v in os.environ.items() if k.startswith("NSMBU_CLOUD69_")},
        flush=True,
    )
    print(nsmbu.open(PACK, area=AREA, entrance=ENTRANCE), flush=True)
    nsmbu.wait_course(pack=PACK)
    nsmbu.fail_when(nsmbu.left_pack(PACK), "left pack")
    nsmbu.fly_cheats()
    nsmbu.teleport(*GOAL)
    path = OUT / f"bisect_{tag}_full.png"
    im = None
    deadline = time.monotonic() + 30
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
        a = np.asarray(cand)
        mean = a.mean(axis=(0, 1))
        bright = int(((a[:, :, 0] >= 220) & (a[:, :, 1] >= 220) & (a[:, :, 2] >= 220)).sum())
        soft = soft_body(cand)
        mf = mag_frac(soft)
        if bright >= 20000 and (mean[2] > mean[1] or mf > 0.05):
            im = cand
            print(
                tag,
                "ok bright",
                bright,
                "mean",
                mean.round(1),
                "soft_mag",
                round(mf, 4),
                flush=True,
            )
            break
        nsmbu.wait_frames(15)
    else:
        raise SystemExit(f"{tag} bad frame")
    soft = soft_body(im)
    soft.save(OUT / f"bisect_{tag}_soft.png")
    ImageEnhance.Contrast(soft).enhance(2.5).save(OUT / f"bisect_{tag}_soft_contrast.png")
    annot = im.copy()
    d = ImageDraw.Draw(annot)
    w, h = im.size
    br = (int(BR[0] * w), int(BR[1] * h), int(BR[2] * w), int(BR[3] * h))
    bw, bh = br[2] - br[0], br[3] - br[1]
    soft_box = (
        br[0] + int(SOFT[0] * bw),
        br[1] + int(SOFT[1] * bh),
        br[0] + int(SOFT[2] * bw),
        br[1] + int(SOFT[3] * bh),
    )
    d.rectangle(br, outline=(255, 255, 0), width=3)
    d.rectangle(soft_box, outline=(255, 0, 255), width=3)
    annot.save(OUT / f"bisect_{tag}_annot.png")
    mf = mag_frac(soft)
    packs = []
    if LOG.is_file():
        for line in LOG.read_text(errors="ignore").splitlines():
            if "probe-magenta" in line and "pack " in line:
                packs.append(line.strip())
    print(tag, "soft_mag", round(mf, 4), "probe_log_lines", len(packs), flush=True)
    for line in packs[-30:]:
        print(" ", line, flush=True)
    return mf, path


for k in list(os.environ):
    if k.startswith("NSMBU_CLOUD69_") and k not in (
        "NSMBU_CLOUD69_PROBE_PS",
        "NSMBU_CLOUD69_PROBE_HASH",
    ):
        os.environ.pop(k, None)
if "NSMBU_CLOUD69_PROBE_HASH" in os.environ and os.environ["NSMBU_CLOUD69_PROBE_HASH"].strip():
    tag = "hash"
elif os.environ.get("NSMBU_CLOUD69_PROBE_PS") == "1":
    tag = "allps"
else:
    os.environ["NSMBU_CLOUD69_PROBE_PS"] = "1"
    tag = "allps"
mf, _ = probe_boot(tag)
print(
    "VERDICT: soft hatch ROI magenta" if mf >= 0.05 else "VERDICT: soft hatch ROI not magenta",
    flush=True,
)