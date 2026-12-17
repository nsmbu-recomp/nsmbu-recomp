"""Native 720p vs 1440p→720 downscale compare for #69 soft-cloud BR crop.

Boots resScale=1, screenshots; boots resScale=2, screenshots; Lanczos-
downscales the 1440p frame to 1280x720; writes side-by-side and diff of
the BR soft-cloud region under .tmp/game-verify/cloud69/.

    timeout 420 python tools/scripting/cloud69_720_vs_downscale.py -s cloud69
"""

import hashlib
import sys
import time
from pathlib import Path

import numpy as np
from PIL import Image, ImageChops, ImageEnhance, ImageOps

import nsmbu

session = nsmbu.session("cloud69")
OUT = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / "cloud69"
SETTINGS = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / "cloud69" / "settings.ini"
GOAL = (472.0, -608.0, 3000.0)
PACK = "1-1"
AREA = 2
ENTRANCE = 0
# Relative BR soft-cloud / sky wall region (matches prior cloud69 crops).
BR = (0.55, 0.45, 0.95, 0.92)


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
    print(f"settings resScale={scale}", flush=True)


def wait_ready(timeout=180):
    deadline = time.monotonic() + timeout
    last = 0.0
    while True:
        status = session.status()
        full = session.exchange({"cmd": "status"})
        session.pulse(status)
        now = time.monotonic()
        if now - last >= 2.0:
            print(
                f"{status} area={full.get('area')} course={full.get('course')}",
                flush=True,
            )
            last = now
        player = status.player or {}
        x = float(player.get("x", 0))
        y = float(player.get("y", 0))
        if (
            status.pack == PACK
            and full.get("area")
            and full.get("course")
            and abs(x) > 50
            and y < -200
        ):
            return status
        if now >= deadline:
            raise SystemExit(f"timeout waiting for {PACK}: {status}")
        time.sleep(0.25)


def boot_and_shot(scale: int) -> Image.Image:
    write_settings(scale)
    try:
        session.close()
    except nsmbu.GameError:
        pass
    time.sleep(0.5)
    print(session.open(PACK, area=AREA, entrance=ENTRANCE), flush=True)
    session.watch(quiet=None)
    wait_ready()
    session.settings(cheatsEnabled=True, noclip=True, infiniteTime=True, superStar=False)
    time.sleep(0.2)
    session.teleport(*GOAL)
    time.sleep(0.8)
    # Arm after ready so Boot does not trip left_pack.
    session.fail_when(nsmbu.left_pack(PACK), f"left {PACK}")

    want = (1280 * scale, 720 * scale)
    path = OUT / f"cmp_{scale}x_full.png"
    OUT.mkdir(parents=True, exist_ok=True)
    im = None
    for attempt in range(80):
        shot = session.screenshot(str(path))
        try:
            im = Image.open(shot).convert("RGB")
            if im.size == want:
                break
        except Exception:
            pass
        time.sleep(0.15)
    if im is None or im.size != want:
        raise SystemExit(f"expected {want}, got {getattr(im, 'size', None)}")
    print(f"scale={scale} full={im.size}", flush=True)
    return im


def br_crop(im: Image.Image) -> Image.Image:
    w, h = im.size
    box = (
        int(BR[0] * w),
        int(BR[1] * h),
        int(BR[2] * w),
        int(BR[3] * h),
    )
    return im.crop(box)


def row_blue_stats(crop: Image.Image):
    a = np.asarray(crop).astype(float)
    left = a[:, : a.shape[1] // 2]
    b = left[:, :, 2].mean(1)
    return float(b.std()), float(np.abs(np.diff(b)).max())


def main(argv):
    if argv:
        raise SystemExit(
            "usage: python tools/scripting/cloud69_720_vs_downscale.py -s NAME"
        )
    OUT.mkdir(parents=True, exist_ok=True)

    native720 = boot_and_shot(1)
    hi1440 = boot_and_shot(2)

    down720 = hi1440.resize((1280, 720), Image.Resampling.LANCZOS)

    native720.save(OUT / "cmp_native_720.png")
    down720.save(OUT / "cmp_down_720.png")
    hi1440.save(OUT / "cmp_native_1440.png")

    br_n = br_crop(native720)
    br_d = br_crop(down720)
    # Same pixel size after downscale; BR fractions match.
    if br_n.size != br_d.size:
        br_d = br_d.resize(br_n.size, Image.Resampling.LANCZOS)

    br_n.save(OUT / "cmp_br_native_720.png")
    br_d.save(OUT / "cmp_br_down_720.png")
    ImageEnhance.Contrast(br_n).enhance(2.5).save(OUT / "cmp_br_native_720_contrast.png")
    ImageEnhance.Contrast(br_d).enhance(2.5).save(OUT / "cmp_br_down_720_contrast.png")

    side = Image.new("RGB", (br_n.width * 2 + 8, br_n.height))
    side.paste(br_n, (0, 0))
    side.paste(br_d, (br_n.width + 8, 0))
    side.save(OUT / "cmp_br_side.png")
    ImageEnhance.Contrast(side).enhance(2.5).save(OUT / "cmp_br_side_contrast.png")

    diff = ImageChops.difference(br_n, br_d)
    diff_boost = ImageOps.autocontrast(diff, cutoff=1)
    diff.save(OUT / "cmp_br_diff.png")
    diff_boost.save(OUT / "cmp_br_diff_boost.png")

    a_n = np.asarray(br_n).astype(float)
    a_d = np.asarray(br_d).astype(float)
    mae = float(np.abs(a_n - a_d).mean())
    rmse = float(np.sqrt(((a_n - a_d) ** 2).mean()))
    n_std, n_jump = row_blue_stats(br_n)
    d_std, d_jump = row_blue_stats(br_d)

    print(
        f"native720 md5={hashlib.md5(br_n.tobytes()).hexdigest()[:12]} "
        f"Bstd={n_std:.2f} maxjump={n_jump:.2f}",
        flush=True,
    )
    print(
        f"down720   md5={hashlib.md5(br_d.tobytes()).hexdigest()[:12]} "
        f"Bstd={d_std:.2f} maxjump={d_jump:.2f}",
        flush=True,
    )
    print(f"br MAE={mae:.3f} RMSE={rmse:.3f} size={br_n.size}", flush=True)
    print(
        f"wrote {OUT}/cmp_br_side.png cmp_br_diff_boost.png "
        f"cmp_br_native_720.png cmp_br_down_720.png",
        flush=True,
    )
    # Leave session on 2x for continued work.
    write_settings(2)
    print("done; left open at resScale=2", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
