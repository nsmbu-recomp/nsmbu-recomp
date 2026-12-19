"""Crop soft-cloud ROI and report whether it looks magenta (#69 probe).

    nsmbu-agent py -s cloud69 probes/cloud69/cloud69_probe_check.py
"""
import numpy as np
from PIL import Image

from _cloud69 import fly_to_goal, out_dir, stamp, shot

fly_to_goal(frames_after=48)
written = shot(stamp("probe"))
im = Image.open(written).convert("RGB")
tight = im.crop((1664, 792, 2508, 1368))
crop_path = out_dir() / "probe_br_tight.png"
tight.save(crop_path)
a = np.asarray(tight).astype(np.float64)
h, w, _ = a.shape
roi = a[h // 3 : h // 2, w // 6 : w // 2]
r, g, b = roi.mean(axis=(0, 1))
mag = (a[:, :, 0] > 180) & (a[:, :, 1] < 120) & (a[:, :, 2] > 180)
soft_mag = r > g + 40 and b > g + 40
print(f"shot={written}", flush=True)
print(f"soft_roi_mean RGB=({r:.1f},{g:.1f},{b:.1f})", flush=True)
print(f"magenta_px={int(mag.sum())} soft_cloud_magenta={soft_mag}", flush=True)
print("VERDICT: soft cloud MAGENTA" if soft_mag else "VERDICT: soft cloud not magenta", flush=True)