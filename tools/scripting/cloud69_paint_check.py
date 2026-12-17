"""Boot cloud69 at GOAL after a soft-cloud rewrite (#69). Leave open for TV check.

Default: 4K (resScale=3). Override with NSMBU_CLOUD69_SCALE=2 for 1440p.

    timeout 300 python tools/scripting/cloud69_paint_check.py -s cloud69
"""

import os
import shutil
import sys
import time
from pathlib import Path

from PIL import Image

import nsmbu

session = nsmbu.session("cloud69")
CACHE = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / "cloud69" / "shadercache"
SETTINGS = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / "cloud69" / "settings.ini"
LOG = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / "cloud69" / "logs" / "nsmbu.log"
OUT = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / "cloud69" / "look"
GOAL = (472.0, -608.0, 3000.0)
PACK = "1-1"


def scale() -> int:
    raw = os.environ.get("NSMBU_CLOUD69_SCALE", "3")
    try:
        v = int(raw)
    except ValueError:
        v = 3
    return 3 if v < 1 else v


def write_settings(s: int):
    lines = {
        "cheatsEnabled": "1",
        "infiniteTime": "1",
        "noclip": "0",
        "superStar": "0",
        "resScale": str(s),
        "windowWidth": str(1280 * s),
        "windowHeight": str(720 * s),
    }
    if SETTINGS.is_file():
        for raw in SETTINGS.read_text().splitlines():
            if "=" not in raw or raw.lstrip().startswith("#"):
                continue
            key, _, value = raw.partition("=")
            key = key.strip()
            if key not in lines:
                lines[key] = value.strip()
    text = "# New Super Mario Bros. U settings\n"
    for key, value in sorted(lines.items()):
        text += f"{key}={value}\n"
    SETTINGS.parent.mkdir(parents=True, exist_ok=True)
    SETTINGS.write_text(text)


def main(argv):
    if argv:
        raise SystemExit("usage: python tools/scripting/cloud69_paint_check.py -s NAME")
    s = scale()
    want = (1280 * s, 720 * s)
    write_settings(s)
    try:
        session.close()
    except nsmbu.GameError:
        pass
    time.sleep(0.4)
    shutil.rmtree(CACHE, ignore_errors=True)
    print(f"boot resScale={s} window={want[0]}x{want[1]}", flush=True)
    print(session.open(PACK, area=2, entrance=0), flush=True)
    deadline = time.monotonic() + 180
    while time.monotonic() < deadline:
        status = session.status()
        full = session.exchange({"cmd": "status"})
        session.pulse(status)
        player = status.player or {}
        if (
            status.pack == PACK
            and full.get("area")
            and abs(float(player.get("x", 0))) > 50
            and float(player.get("y", 0)) < -200
        ):
            break
        time.sleep(0.25)
    else:
        raise SystemExit("timeout ready")
    session.settings(cheatsEnabled=True, noclip=True, infiniteTime=True, superStar=False)
    session.teleport(*GOAL)
    time.sleep(2.0)
    disabled = os.environ.get("NSMBU_CLOUD69_DISABLE") == "1"
    for _ in range(120):
        t = LOG.read_text() if LOG.is_file() else ""
        hits = [ln for ln in t.splitlines() if "cloud-lod" in ln or "probe-magenta" in ln]
        if hits:
            print(hits[-1], flush=True)
            break
        if disabled and "pixel shader" in t and "49A7" in t:
            print("DISABLE=1 (no cloud-lod rewrite expected)", flush=True)
            break
        time.sleep(0.25)
    else:
        if not disabled:
            raise SystemExit("no cloud-lod / probe rewrite in log")
        print("DISABLE=1; continuing without rewrite log", flush=True)
    OUT.mkdir(parents=True, exist_ok=True)
    path = OUT / f"paint_cloud_lod_{s}x.png"
    deadline = time.monotonic() + 25.0
    while time.monotonic() < deadline:
        shot = session.screenshot(str(path))
        try:
            im = Image.open(shot).convert("RGB")
        except Exception:
            time.sleep(0.15)
            continue
        if im.size != want:
            time.sleep(0.2)
            continue
        bright = sum(1 for r, g, b in im.getdata() if r >= 220 and g >= 220 and b >= 220)
        if bright >= 40000:
            print(f"bright={bright} size={im.size}", flush=True)
            break
        time.sleep(0.25)
    print(f"wrote {path}", flush=True)
    print("LOOK AT THE TV: grad mode (textureGrad from sem3 + bias). Check hatch vs mush.", flush=True)
    print(f"left open at resScale={s}", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
