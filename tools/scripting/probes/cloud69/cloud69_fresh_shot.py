"""Fresh uniquely-named screenshot for #69 (attach to a running cloud69 session).

    nsmbu-agent py -s cloud69 probes/cloud69/cloud69_fresh_shot.py
"""
import time
from pathlib import Path
from PIL import Image, ImageEnhance
import hashlib
import nsmbu

print(nsmbu.status(), flush=True)
out_dir = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / nsmbu.name()
out = out_dir / f"verify_{int(time.time())}.png"
path = nsmbu.screenshot(str(out))
# wait until PNG readable and stable
for _ in range(50):
    try:
        im = Image.open(path).convert("RGB")
        if im.size == (2560, 1440):
            break
    except Exception:
        pass
    time.sleep(0.1)
else:
    raise SystemExit(f"bad shot {path}")
box = (1408, 648, 2432, 1324)
tight = (1664, 792, 2508, 1368)
crop = im.crop(box)
print("md5 wide", hashlib.md5(crop.tobytes()).hexdigest(), flush=True)
pre = Image.open(out_dir / "focus_br_wide.png").convert("RGB")
print("md5 pre ", hashlib.md5(pre.tobytes()).hexdigest(), flush=True)
crop.save(out_dir / "verify_br_wide.png")
ImageEnhance.Contrast(crop).enhance(2.5).save(out_dir / "verify_br_wide_contrast.png")
t = im.crop(tight)
t.save(out_dir / "verify_br_tight.png")
ImageEnhance.Contrast(t).enhance(2.5).save(out_dir / "verify_br_tight_contrast.png")
import numpy as np
a, b = np.asarray(crop), np.asarray(pre)
d = np.abs(a.astype(int) - b.astype(int))
print("maxdiff", d.max(), "changed", int((d.max(axis=2) > 0).sum()), flush=True)
