"""Check whether soft cloud is magenta without painting Mario/blocks (#69).

    nsmbu-agent py -s cloud69 probes/cloud69/cloud69_probe_scope.py
"""
import numpy as np
from PIL import Image

from _cloud69 import fly_to_goal, out_dir, stamp, shot

fly_to_goal(frames_after=30)
written = shot(stamp("probe_scope"))
im = Image.open(written).convert("RGB")
a = np.asarray(im).astype(np.float64)


def frac(r):
    m = (r[:, :, 0] > 180) & (r[:, :, 1] < 120) & (r[:, :, 2] > 180)
    return float(m.mean())


soft = frac(a[792:1368, 1664:2508])
mario = frac(a[600:1100, 200:700])
blocks = frac(a[700:1200, 2300:2550])
full = frac(a)
print(f"shot={written}", flush=True)
print(
    f"magenta soft={soft:.3f} mario={mario:.3f} blocks={blocks:.3f} full={full:.3f}",
    flush=True,
)
hit = soft > 0.4 and mario < 0.15 and blocks < 0.15
print(
    "VERDICT: soft-cloud-local magenta" if hit else "VERDICT: not soft-cloud-local",
    flush=True,
)
im.crop((1664, 792, 2508, 1368)).save(out_dir() / "probe_scope_br.png")