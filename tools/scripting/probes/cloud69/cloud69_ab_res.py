"""A/B the #69 BR crop at resScale 1 vs 2 without closing mid-shot.

    nsmbu-agent py -s cloud69 probes/cloud69/cloud69_ab_res.py

Writes settings, relaunches via close+open, captures BR crops.
"""
import hashlib
import time
from pathlib import Path

from PIL import Image, ImageEnhance
import numpy as np

import nsmbu

OUT = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / nsmbu.name()
GOAL = (472.0, -608.0, 3000.0)
PACK = "1-1"
SETTINGS = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / nsmbu.name() / "settings.ini"


def write_settings(scale: int):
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


def boot(scale: int):
    write_settings(scale)
    try:
        nsmbu.close()
    except Exception:
        pass
    time.sleep(0.5)
    print(nsmbu.open(PACK, area=2, entrance=0), flush=True)
    nsmbu.watch(quiet=None)
    nsmbu.wait(
        lambda s: s.pack == PACK and s.player and abs(float(s.player.get("x", 0))) > 50,
        timeout=180,
    )
    nsmbu.settings(cheatsEnabled=True, noclip=True, infiniteTime=True, superStar=False)
    nsmbu.teleport(*GOAL)
    time.sleep(0.8)
    # wait for internal res to latch
    want = (1280 * scale, 720 * scale)
    path = OUT / f"ab_clean_{scale}x_{int(time.time())}.png"
    OUT.mkdir(parents=True, exist_ok=True)
    im = None
    for _ in range(80):
        shot = nsmbu.screenshot(str(path))
        try:
            im = Image.open(shot).convert("RGB")
            if im.size == want:
                break
        except Exception:
            pass
        time.sleep(0.15)
    if im is None or im.size != want:
        raise SystemExit(f"bad shot scale={scale} size={getattr(im, 'size', None)}")
    # relative BR crop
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
# restore 2x for continued work
write_settings(2)
print("done; left on 2x", flush=True)
