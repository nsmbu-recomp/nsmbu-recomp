"""Verify soft-cloud LOD bias at resScale=2 for #69. Leaves cloud69 open."""

import hashlib
import time
from pathlib import Path

import numpy as np
from PIL import Image, ImageEnhance

import nsmbu
from cloud_banding_69 import AREA, ENTRANCE, GOAL, PACK, write_boot_settings

session = nsmbu.session("cloud69")
OUT = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / "cloud69"
OUT.mkdir(parents=True, exist_ok=True)
TIGHT = (1664, 792, 2508, 1368)
SETTINGS = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / "cloud69" / "settings.ini"


def wait_ready(timeout=180):
    deadline = time.monotonic() + timeout
    last = 0.0
    while time.monotonic() < deadline:
        status = session.status()
        full = session.exchange({"cmd": "status"})
        session.pulse(status)
        now = time.monotonic()
        if now - last >= 2.0:
            print(f"{status} area={full.get('area')}", flush=True)
            last = now
        player = status.player or {}
        if (
            status.pack == PACK
            and full.get("area")
            and abs(float(player.get("x", 0))) > 50
            and float(player.get("y", 0)) < -200
        ):
            return
        time.sleep(0.25)
    raise SystemExit("timeout waiting for course")


try:
    session.close()
except Exception:
    pass
time.sleep(0.5)
Path("/tmp/nsmbu-recomp/agent-cloud69.url").unlink(missing_ok=True)
write_boot_settings(SETTINGS)
session.open(PACK, area=AREA, entrance=ENTRANCE)
wait_ready()
session.fail_when(nsmbu.left_pack(PACK), "left pack")
session.settings(cheatsEnabled=True, noclip=True, superStar=False, infiniteTime=True)
session.teleport(*GOAL)
time.sleep(0.5)
session.settings(noclip=False)
time.sleep(0.3)

path = None
im = None
for _ in range(30):
    path = Path(session.screenshot(str(OUT / f"lod_{int(time.time())}.png")))
    try:
        im = Image.open(path).convert("RGB")
        if im.size == (2560, 1440):
            break
    except Exception:
        pass
    time.sleep(0.2)
else:
    raise SystemExit(f"bad shot {path}")

crop = im.crop(TIGHT)
crop.save(OUT / "lod_br.png")
ImageEnhance.Contrast(crop).enhance(2.5).save(OUT / "lod_br_contrast.png")
arr = np.asarray(crop).astype(np.float32)
r, g, b = arr[:, :, 0], arr[:, :, 1], arr[:, :, 2]
cloud = (r > 180) & (g > 200) & (b > 220) & (r + g + b > 620)
lum = 0.2126 * r + 0.7152 * g + 0.0722 * b
lap = np.abs(
    lum[1:-1, 1:-1] * 4
    - lum[1:-1, :-2]
    - lum[1:-1, 2:]
    - lum[:-2, 1:-1]
    - lum[2:, 1:-1]
)
m = cloud[1:-1, 1:-1]
hf = float(lap[m].mean()) if m.any() else 0.0
print(
    f"md5={hashlib.md5(crop.tobytes()).hexdigest()} cloud_hf={hf:.4f} size={im.size}",
    flush=True,
)
print("done", flush=True)
