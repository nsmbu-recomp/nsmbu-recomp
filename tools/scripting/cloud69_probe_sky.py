"""Check whether the horizontal blue sky bands are magenta (#69)."""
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
    time.sleep(0.5)
    OUT.mkdir(parents=True, exist_ok=True)
    path = OUT / f"probe_sky_{int(time.time())}.png"
    shot = session.screenshot(str(path))
    im = None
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
    a = np.asarray(im).astype(np.float64)

    def frac(r):
        m = (r[:, :, 0] > 180) & (r[:, :, 1] < 120) & (r[:, :, 2] > 180)
        return float(m.mean())

    # User crop: horizontal blue bands left of the soft white cloud.
    sky = frac(a[850:1150, 1700:2100])
    soft = frac(a[1000:1250, 2000:2350])
    blocks = frac(a[700:1200, 2300:2550])
    full = frac(a)
    print(f"shot={shot}", flush=True)
    print(
        f"magenta sky_bands={sky:.3f} soft_cloud={soft:.3f} blocks={blocks:.3f} full={full:.3f}",
        flush=True,
    )
    hit = sky > 0.4 and blocks < 0.2
    print(
        "VERDICT: sky-band-local magenta" if hit else "VERDICT: not sky-band-local",
        flush=True,
    )
    im.crop((1664, 792, 2508, 1368)).save(OUT / "probe_sky_br.png")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
