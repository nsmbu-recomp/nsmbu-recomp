"""Stable screenshot of the live cloud69 session at any Internal resolution.

The game writes screenshots asynchronously, so a copy taken right after
`screenshot()` can race the next frame. This waits until two reads of the
file agree, then copies to a uniquely named file.

    python tools/scripting/cloud69_shot.py -s cloud69 TAG
"""

import hashlib
import sys
import time
from pathlib import Path

from PIL import Image

import nsmbu

session = nsmbu.session("cloud69")
tag = sys.argv[1] if len(sys.argv) > 1 else "shot"
OUT = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / "cloud69"
OUT.mkdir(parents=True, exist_ok=True)
# The capture is async and the path may hold a previous run's picture:
# two identical reads of a stale file look "stable". Clear it first.
raw = OUT / f"raw_{tag}.png"
raw.unlink(missing_ok=True)
path = session.screenshot(str(raw))

im = None
prev = None
for _ in range(80):
    try:
        cand = Image.open(path).convert("RGB")
        cand.load()
        data = cand.tobytes()
        if prev is not None and data == prev:
            im = cand
            break
        prev = data
    except Exception:
        pass
    time.sleep(0.3)
if im is None:
    raise SystemExit(f"unstable screenshot {path}")

final = OUT / f"{tag}.png"
im.save(final)
print(f"{final} size={im.size} md5={hashlib.md5(im.tobytes()).hexdigest()[:12]}", flush=True)
