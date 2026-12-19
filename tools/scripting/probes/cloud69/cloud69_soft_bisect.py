"""Binary-search which pack paints soft-cloud midtones (medium magenta, #69).

Skips HUD pack 2802e519. Leaves the winning hash painted and the game open.

    timeout 900 nsmbu-agent py -s cloud69 probes/cloud69/cloud69_soft_bisect.py
"""

from __future__ import annotations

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
HUD = "2802e519ac163806"
AA = "50e29e8929cea348"

SEEDS = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / nsmbu.name() / "look" / "bisect_allps_packs.txt"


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


def load_seeds() -> list[str]:
    packs = []
    if SEEDS.is_file():
        for line in SEEDS.read_text().splitlines():
            h = line.strip().lower()
            if h and h not in (HUD, AA):
                packs.append(h)
    if not packs:
        raise SystemExit(f"no seeds in {SEEDS}; run PROBE_PS=1 once first")
    return packs


def bisect_boot(tag: str, hashes: list[str]) -> float:
    for k in list(os.environ):
        if k.startswith("NSMBU_CLOUD69_"):
            os.environ.pop(k, None)
    os.environ["NSMBU_CLOUD69_PROBE_HASH"] = ",".join(hashes)
    try:
        nsmbu.close()
    except Exception:
        pass
    shutil.rmtree(CACHE, ignore_errors=True)
    boot()
    print(
        f"boot {tag} n={len(hashes)} hashes={','.join(hashes[:6])}{'...' if len(hashes)>6 else ''}",
        flush=True,
    )
    print(nsmbu.open(PACK, area=2, entrance=0), flush=True)
    nsmbu.wait_course(pack=PACK)
    nsmbu.fail_when(nsmbu.left_pack(PACK), "left pack")
    nsmbu.fly_cheats()
    nsmbu.teleport(*GOAL)
    nsmbu.wait_frames(120)
    for _ in range(80):
        t = LOG.read_text() if LOG.is_file() else ""
        if "probe-magenta" in t:
            break
        nsmbu.wait_frames(15)
    path = OUT / f"softbisect_{tag}_full.png"
    im = None
    deadline = time.monotonic() + 25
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
        im = cand
        break
    if im is None:
        raise SystemExit(f"{tag} no shot")
    soft = soft_body(im)
    soft.save(OUT / f"softbisect_{tag}_soft.png")
    ImageEnhance.Contrast(soft).enhance(2.5).save(OUT / f"softbisect_{tag}_soft_contrast.png")
    mf = mag_frac(soft)
    print(f"{tag} soft_mag={mf:.4f}", flush=True)
    (OUT / f"softbisect_{tag}_hashes.txt").write_text("\n".join(hashes) + "\n")
    return mf


packs = load_seeds()
print(f"seeds={len(packs)} (excluded HUD/AA)", flush=True)
mf = bisect_boot("all", packs)
if mf < 0.05:
    print("VERDICT: soft ROI not magenta even with all non-HUD packs — stop", flush=True)
    raise SystemExit(1)
cur = packs
round_i = 0
while len(cur) > 1:
    round_i += 1
    mid = (len(cur) + 1) // 2
    a, b = cur[:mid], cur[mid:]
    mf_a = bisect_boot(f"r{round_i}A", a)
    if mf_a >= 0.05:
        cur = a
        print(f"keep A ({len(cur)})", flush=True)
        continue
    mf_b = bisect_boot(f"r{round_i}B", b)
    if mf_b >= 0.05:
        cur = b
        print(f"keep B ({len(cur)})", flush=True)
        continue
    print("VERDICT: neither half painted soft ROI — ambiguous", flush=True)
    raise SystemExit(2)
winner = cur[0]
mf = bisect_boot("winner", [winner])
print(f"WINNER {winner} soft_mag={mf:.4f}", flush=True)
print("LOOK AT THE TV: that pack is medium magenta. Soft clouds?", flush=True)
print("left open at resScale=2", flush=True)
raise SystemExit(0 if mf >= 0.05 else 3)