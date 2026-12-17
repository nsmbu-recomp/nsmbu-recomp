"""Crop soft-cloud ROI and report whether it looks magenta (#69 probe)."""
import sys
import time
from pathlib import Path

import numpy as np
from PIL import Image

import nsmbu

session = nsmbu.session("cloud69")
OUT = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / "cloud69"
GOAL = (472.0, -608.0, 3000.0)


def main():
    session.settings(cheatsEnabled=True, noclip=True, infiniteTime=True, superStar=False)
    session.teleport(*GOAL)
    time.sleep(0.8)
    OUT.mkdir(parents=True, exist_ok=True)
    path = OUT / f"probe_{int(time.time())}.png"
    shot = session.screenshot(str(path))
    # wait for readable 1440p
    for _ in range(50):
        try:
            im = Image.open(shot).convert("RGB")
            if im.size == (2560, 1440):
                break
        except Exception:
            pass
        time.sleep(0.1)
    else:
        raise SystemExit(f"bad shot {shot}")
    tight = im.crop((1664, 792, 2508, 1368))
    crop_path = OUT / "probe_br_tight.png"
    tight.save(crop_path)
    a = np.asarray(tight).astype(np.float64)
    h, w, _ = a.shape
    roi = a[h // 3 : h // 2, w // 6 : w // 2]
    r, g, b = roi.mean(axis=(0, 1))
    mag = (a[:, :, 0] > 180) & (a[:, :, 1] < 120) & (a[:, :, 2] > 180)
    soft_mag = r > g + 40 and b > g + 40
    print(f"shot={shot}", flush=True)
    print(f"soft_roi_mean RGB=({r:.1f},{g:.1f},{b:.1f})", flush=True)
    print(f"magenta_px={int(mag.sum())} soft_cloud_magenta={soft_mag}", flush=True)
    print("VERDICT: soft cloud MAGENTA" if soft_mag else "VERDICT: soft cloud not magenta", flush=True)
    return 0 if True else 1


if __name__ == "__main__":
    raise SystemExit(main())
