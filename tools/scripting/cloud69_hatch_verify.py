"""Verify UV-locked soft-cloud hatch at 1440 vs 720 (#69).

Boots 2x then 1x at GOAL, writes soft-body side-by-side under look/.

    timeout 420 python tools/scripting/cloud69_hatch_verify.py -s cloud69
"""

import hashlib
import shutil
import sys
import time
from pathlib import Path

from PIL import Image, ImageDraw, ImageEnhance

import nsmbu

session = nsmbu.session("cloud69")
OUT = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / "cloud69" / "look"
CACHE = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / "cloud69" / "shadercache"
SETTINGS = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / "cloud69" / "settings.ini"
GOAL = (472.0, -608.0, 3000.0)
PACK = "1-1"
BR = (0.55, 0.45, 0.95, 0.92)
SOFT = (0.45, 0.35, 0.90, 0.80)


def write_settings(scale: int):
    lines = {
        "cheatsEnabled": "1",
        "infiniteTime": "1",
        "noclip": "0",
        "superStar": "0",
        "resScale": str(scale),
        "windowWidth": "2560" if scale >= 2 else "1280",
        "windowHeight": "1440" if scale >= 2 else "720",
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


def boot_shot(scale: int) -> Image.Image:
    write_settings(scale)
    try:
        session.close()
    except nsmbu.GameError:
        pass
    time.sleep(0.4)
    if scale == 2:
        shutil.rmtree(CACHE, ignore_errors=True)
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
    log = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / "cloud69" / "logs" / "nsmbu.log"
    if scale == 2:
        for _ in range(80):
            t = log.read_text() if log.is_file() else ""
            hits = [ln for ln in t.splitlines() if "cloud-composite" in ln]
            if hits:
                print(hits[-1], flush=True)
                break
            time.sleep(0.25)
    want = (1280 * scale, 720 * scale)
    path = OUT / f"hatch_{scale}x_full.png"
    OUT.mkdir(parents=True, exist_ok=True)
    im = None
    # Soft clouds can lag a few seconds after teleport at 2x; require near-white
    # pixels in-frame so the soft-body crop is not empty sky.
    deadline = time.monotonic() + 20.0
    while time.monotonic() < deadline:
        shot = session.screenshot(str(path))
        try:
            cand = Image.open(shot).convert("RGB")
        except Exception:
            time.sleep(0.15)
            continue
        if cand.size != want:
            time.sleep(0.15)
            continue
        bright = sum(
            1 for r, g, b in cand.getdata() if r >= 220 and g >= 220 and b >= 220
        )
        im = cand
        if bright >= 40000:
            print(f"{scale}x bright={bright}", flush=True)
            break
        time.sleep(0.25)
    else:
        if im is None or im.size != want:
            raise SystemExit(f"bad size {getattr(im, 'size', None)}")
        bright = sum(
            1 for r, g, b in im.getdata() if r >= 220 and g >= 220 and b >= 220
        )
        print(f"{scale}x bright={bright} (soft clouds sparse)", flush=True)
    return im


def soft_body(im: Image.Image) -> Image.Image:
    w, h = im.size
    br = im.crop((int(BR[0] * w), int(BR[1] * h), int(BR[2] * w), int(BR[3] * h)))
    bw, bh = br.size
    return br.crop(
        (int(SOFT[0] * bw), int(SOFT[1] * bh), int(SOFT[2] * bw), int(SOFT[3] * bh))
    )


def main(argv):
    if argv:
        raise SystemExit("usage: python tools/scripting/cloud69_hatch_verify.py -s NAME")
    im2 = boot_shot(2)
    im1 = boot_shot(1)
    s1 = soft_body(im1)
    s2 = soft_body(im2)
    s2r = s2.resize(s1.size, Image.Resampling.LANCZOS)
    s1.save(OUT / "hatch_soft_720.png")
    s2.save(OUT / "hatch_soft_1440.png")
    ImageEnhance.Contrast(s1).enhance(2.5).save(OUT / "hatch_soft_720_contrast.png")
    ImageEnhance.Contrast(s2).enhance(2.5).save(OUT / "hatch_soft_1440_contrast.png")
    side = Image.new("RGB", (s1.width * 2 + 8, s1.height), (0, 0, 0))
    side.paste(s1, (0, 0))
    side.paste(s2r, (s1.width + 8, 0))
    draw = ImageDraw.Draw(side)
    draw.text((2, 2), "720", fill=(255, 255, 0))
    draw.text((s1.width + 10, 2), "1440", fill=(255, 255, 0))
    side.save(OUT / "hatch_soft_side.png")
    ImageEnhance.Contrast(side).enhance(2.5).save(OUT / "hatch_soft_side_contrast.png")
    print(
        f"720 md5={hashlib.md5(s1.tobytes()).hexdigest()[:12]} "
        f"1440 md5={hashlib.md5(s2.tobytes()).hexdigest()[:12]}",
        flush=True,
    )
    print(f"wrote {OUT}/hatch_soft_side_contrast.png", flush=True)
    write_settings(2)
    print("done; left open at resScale=2", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
