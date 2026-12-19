"""Fresh uniquely-named screenshot for #69 (attach to a running cloud69 session).

    nsmbu-agent py -s cloud69 probes/cloud69/cloud69_fresh_shot.py
"""
import hashlib

from PIL import Image, ImageEnhance
import numpy as np
import nsmbu

from _cloud69 import out_dir, stamp, shot

print(nsmbu.status(), flush=True)
out_dir_path = out_dir()
pre = Image.open(out_dir_path / "focus_br_wide.png").convert("RGB")
written = shot(stamp("verify"))
im = Image.open(written).convert("RGB")
box = (1408, 648, 2432, 1324)
tight = (1664, 792, 2508, 1368)
crop = im.crop(box)
print("md5 wide", hashlib.md5(crop.tobytes()).hexdigest(), flush=True)
print("md5 pre ", hashlib.md5(pre.tobytes()).hexdigest(), flush=True)
crop.save(out_dir_path / "verify_br_wide.png")
ImageEnhance.Contrast(crop).enhance(2.5).save(out_dir_path / "verify_br_wide_contrast.png")
t = im.crop(tight)
t.save(out_dir_path / "verify_br_tight.png")
ImageEnhance.Contrast(t).enhance(2.5).save(out_dir_path / "verify_br_tight_contrast.png")
a, b = np.asarray(crop), np.asarray(pre)
d = np.abs(a.astype(int) - b.astype(int))
print("maxdiff", d.max(), "changed", int((d.max(axis=2) > 0).sum()), flush=True)