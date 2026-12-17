"""Probe composite 2802: solid magenta vs identity PS0 vs area-sample (#69).

    NSMBU_CLOUD69_COMPOSITE=solidmag|identity timeout 300 \\
      python tools/scripting/cloud69_composite_probe.py -s cloud69
"""

import os
import shutil
import sys
import time
from pathlib import Path

from PIL import Image, ImageEnhance

import nsmbu

session = nsmbu.session("cloud69")
OUT = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / "cloud69" / "look"
CACHE = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / "cloud69" / "shadercache"
SETTINGS = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / "cloud69" / "settings.ini"
LOG = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / "cloud69" / "logs" / "nsmbu.log"
GOAL = (472.0, -608.0, 3000.0)
PACK = "1-1"
BR = (0.55, 0.45, 0.95, 0.92)
SOFT = (0.45, 0.35, 0.90, 0.80)


def write_settings(scale: int = 2):
    lines = {
        "cheatsEnabled": "1",
        "infiniteTime": "1",
        "noclip": "0",
        "superStar": "0",
        "resScale": str(scale),
        "windowWidth": "2560" if scale >= 2 else "1280",
        "windowHeight": "1440" if scale >= 2 else "720",
    }
    if SETTINGS.is_file():
        for raw in SETTINGS.read_text().splitlines():
            if "=" not in raw or raw.lstrip().startswith("#"):
                continue
            key, _, value = raw.partition("=")
            key = key.strip()
            if key not in lines:
                lines[key] = value.strip()
    text = "# New Super Mario Bros. U settings\n"
    for key, value in sorted(lines.items()):
        text += f"{key}={value}\n"
    SETTINGS.parent.mkdir(parents=True, exist_ok=True)
    SETTINGS.write_text(text)


def soft_crop(im: Image.Image) -> Image.Image:
    w, h = im.size
    br = im.crop((int(BR[0] * w), int(BR[1] * h), int(BR[2] * w), int(BR[3] * h)))
    bw, bh = br.size
    return br.crop(
        (int(SOFT[0] * bw), int(SOFT[1] * bh), int(SOFT[2] * bw), int(SOFT[3] * bh))
    )


def main(argv):
    if argv:
        raise SystemExit("usage: python tools/scripting/cloud69_composite_probe.py -s NAME")
    mode = os.environ.get("NSMBU_CLOUD69_COMPOSITE", "area")
    tag = mode if mode else "area"
    write_settings(2)
    try:
        session.close()
    except nsmbu.GameError:
        pass
    time.sleep(0.4)
    shutil.rmtree(CACHE, ignore_errors=True)
    print(session.open(PACK, area=2, entrance=0), flush=True)
    deadline = time.monotonic() + 180
    while time.monotonic() < deadline:
        status = session.status()
        full = session.exchange({"cmd": "status"})
        session.pulse(status)
        player = status.player or {}
        if (
            status.pack == PACK
            and full.get("area")
            and abs(float(player.get("x", 0))) > 50
            and float(player.get("y", 0)) < -200
        ):
            break
        time.sleep(0.25)
    else:
        raise SystemExit("timeout ready")
    session.settings(cheatsEnabled=True, noclip=True, infiniteTime=True, superStar=False)
    session.teleport(*GOAL)
    time.sleep(2.0)
    for _ in range(120):
        t = LOG.read_text() if LOG.is_file() else ""
        hits = [ln for ln in t.splitlines() if "cloud-composite" in ln]
        if hits:
            print(hits[-1], flush=True)
            break
        time.sleep(0.25)
    else:
        # Still dump what we got — solidmag may rewrite without the area-sample marker.
        t = LOG.read_text() if LOG.is_file() else ""
        banding = [ln for ln in t.splitlines() if "cloud banding rewrite" in ln]
        print("no cloud-composite line; banding lines:", flush=True)
        for ln in banding[-5:]:
            print(ln, flush=True)
    OUT.mkdir(parents=True, exist_ok=True)
    path = OUT / f"comp_{tag}_full.png"
    want = (2560, 1440)
    im = None
    deadline = time.monotonic() + 25.0
    while time.monotonic() < deadline:
        shot = session.screenshot(str(path))
        try:
            cand = Image.open(shot).convert("RGB")
        except Exception:
            time.sleep(0.15)
            continue
        if cand.size != want:
            time.sleep(0.15)
            continue
        # solidmag: wait until soft ROI is mostly magenta
        if tag == "solidmag":
            soft = soft_crop(cand)
            pix = list(soft.getdata())
            mag = sum(1 for r, g, b in pix if r > 200 and b > 200 and g < 80)
            if mag < max(20, len(pix) // 5):
                time.sleep(0.2)
                continue
            print(f"solidmag soft_magenta_frac={mag/len(pix):.3f}", flush=True)
        im = cand
        break
    if im is None:
        raise SystemExit("no shot")
    soft = soft_crop(im)
    soft.save(OUT / f"comp_{tag}_soft.png")
    ImageEnhance.Contrast(soft).enhance(3.0).save(OUT / f"comp_{tag}_soft_contrast.png")
    # Hatch score: local std of high-pass in soft ROI
    import numpy as np

    g = np.asarray(soft.convert("L"), dtype=float)
    gy, gx = np.gradient(g)
    score = float(np.hypot(gx, gy).mean())
    print(f"mode={tag} soft_grad_mean={score:.4f} size={im.size}", flush=True)
    print(f"wrote {OUT}/comp_{tag}_soft_contrast.png", flush=True)
    print("done; left open at resScale=2", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
