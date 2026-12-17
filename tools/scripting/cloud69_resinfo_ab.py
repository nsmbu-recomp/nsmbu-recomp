"""A/B #69 soft-cloud: guest RESINFO vs host textureSize (NSMBU_RESINFO_HOST=1).

Boots cloud69 twice at resScale=2. Closes between runs. Leaves game closed.
"""

import hashlib
import os
import sys
import time
from pathlib import Path

import numpy as np
from PIL import Image, ImageEnhance

# Ensure env is set before nsmbu launches the binary.
MODE = sys.argv[1] if len(sys.argv) > 1 else "guest"
if MODE == "host":
    os.environ["NSMBU_RESINFO_HOST"] = "1"
else:
    os.environ.pop("NSMBU_RESINFO_HOST", None)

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
            return status
        time.sleep(0.25)
    raise SystemExit("timeout waiting for course")


def shot(tag: str) -> Path:
    # Internal 2x can latch a few frames after mount.
    path = None
    im = None
    for _ in range(30):
        path = Path(session.screenshot(str(OUT / f"resinfo_{tag}_{int(time.time())}.png")))
        try:
            im = Image.open(path).convert("RGB")
            if im.size == (2560, 1440):
                break
        except Exception:
            pass
        time.sleep(0.2)
    else:
        raise SystemExit(f"bad shot {path} size={getattr(im, 'size', None)}")
    crop = im.crop(TIGHT)
    crop.save(OUT / f"resinfo_{tag}_br.png")
    ImageEnhance.Contrast(crop).enhance(2.5).save(OUT / f"resinfo_{tag}_br_contrast.png")
    print(f"{tag} md5={hashlib.md5(crop.tobytes()).hexdigest()} size={im.size}", flush=True)
    return OUT / f"resinfo_{tag}_br.png"


def cloud_hf(path: Path) -> float:
    arr = np.asarray(Image.open(path).convert("RGB")).astype(np.float32)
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
    return float(lap[m].mean()) if m.any() else 0.0


try:
    session.close()
except Exception:
    pass
time.sleep(0.5)
# Drop stale listener URL so open starts a fresh process with the new env.
url = Path("/tmp/nsmbu-recomp/agent-cloud69.url")
if url.exists():
    url.unlink()

write_boot_settings(SETTINGS)
print(f"mode={MODE} NSMBU_RESINFO_HOST={os.environ.get('NSMBU_RESINFO_HOST')}", flush=True)
session.open(PACK, area=AREA, entrance=ENTRANCE)
wait_ready()
session.fail_when(nsmbu.left_pack(PACK), "left pack")
session.settings(cheatsEnabled=True, noclip=True, superStar=False, infiniteTime=True)
session.teleport(*GOAL)
time.sleep(0.5)
session.settings(noclip=False)
time.sleep(0.3)
br = shot(MODE)
print(f"cloud HF {MODE}", cloud_hf(br), flush=True)
print("done", flush=True)
