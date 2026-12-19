"""Check whether the horizontal blue sky bands are magenta (#69).

    nsmbu-agent py -s cloud69 probes/cloud69/cloud69_probe_sky.py
"""
import numpy as np
from PIL import Image

from _cloud69 import fly_to_goal, out_dir, stamp, shot

fly_to_goal(frames_after=30)
written = shot(stamp("probe_sky"))
im = Image.open(written).convert("RGB")
a = np.asarray(im).astype(np.float64)


def frac(r):
    m = (r[:, :, 0] > 180) & (r[:, :, 1] < 120) & (r[:, :, 2] > 180)
    return float(m.mean())


# User crop: horizontal blue bands left of the soft white cloud.
sky = frac(a[850:1150, 1700:2100])
soft = frac(a[1000:1250, 2000:2350])
blocks = frac(a[700:1200, 2300:2550])
full = frac(a)
print(f"shot={written}", flush=True)
print(
    f"magenta sky_bands={sky:.3f} soft_cloud={soft:.3f} blocks={blocks:.3f} full={full:.3f}",
    flush=True,
)
hit = sky > 0.4 and blocks < 0.2
print(
    "VERDICT: sky-band-local magenta" if hit else "VERDICT: not sky-band-local",
    flush=True,
)
im.crop((1664, 792, 2508, 1368)).save(out_dir() / "probe_sky_br.png")