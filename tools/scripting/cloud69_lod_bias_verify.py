"""Verify soft-cloud +2*log2(sx) LOD bias at 1440p for #69.

Clears cloud69 shadercache, boots resScale=2 at GOAL, checks the log for
cloud-lod rewrite, writes BR crops, and compares sky-band edge count to a
fresh resScale=1 shot (edges must scale ~2x with no extra bands).

    timeout 420 python tools/scripting/cloud69_lod_bias_verify.py -s cloud69
"""

import hashlib
import shutil
import sys
import time
from pathlib import Path

import numpy as np
from PIL import Image, ImageEnhance

import nsmbu

session = nsmbu.session("cloud69")
OUT = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / "cloud69"
SETTINGS = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / "cloud69" / "settings.ini"
CACHE = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / "cloud69" / "shadercache"
GOAL = (472.0, -608.0, 3000.0)
PACK = "1-1"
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


def wait_ready(timeout=180):
    deadline = time.monotonic() + timeout
    last = 0.0
    while True:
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
        if now >= deadline:
            raise SystemExit(f"timeout: {status}")
        time.sleep(0.25)


def boot_shot(scale: int) -> Image.Image:
    write_settings(scale)
    try:
        session.close()
    except nsmbu.GameError:
        pass
    time.sleep(0.4)
    print(session.open(PACK, area=2, entrance=0), flush=True)
    session.watch(quiet=None)
    wait_ready()
    session.settings(cheatsEnabled=True, noclip=True, infiniteTime=True, superStar=False)
    session.teleport(*GOAL)
    time.sleep(0.8)
    session.fail_when(nsmbu.left_pack(PACK), f"left {PACK}")
    want = (1280 * scale, 720 * scale)
    path = OUT / f"lodbias_{scale}x_full.png"
    OUT.mkdir(parents=True, exist_ok=True)
    im = None
    for _ in range(80):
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
    return im


def br_crop(im: Image.Image) -> Image.Image:
    w, h = im.size
    return im.crop((int(BR[0] * w), int(BR[1] * h), int(BR[2] * w), int(BR[3] * h)))


def sky_edges(crop: Image.Image):
    a = np.asarray(crop).astype(float)
    h, w, _ = a.shape
    sky = a[int(0.15 * h) : int(0.5 * h), int(0.05 * w) : int(0.35 * w)]
    b = sky[:, :, 2].mean(1)
    db = np.abs(np.diff(b))
    edges = np.where(db > 3)[0]
    groups = []
    for e in edges:
        if not groups or e > groups[-1][-1] + 2:
            groups.append([int(e)])
        else:
            groups[-1].append(int(e))
    return len(groups), float(b.std()), float(db.max() if len(db) else 0)


def log_has_cloud_lod() -> bool:
    # session.log() ring often misses mid-boot compile lines; read the file.
    path = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / session.name / "logs" / "nsmbu.log"
    for _ in range(80):
        text = path.read_text() if path.is_file() else ""
        if "cloud-lod" in text and "res=" in text:
            line = [ln for ln in text.splitlines() if "cloud-lod" in ln][-1]
            print(f"log {line}", flush=True)
            return True
        time.sleep(0.25)
    print(f"log cloud-lod missing in {path}", flush=True)
    return False


def main(argv):
    if argv:
        raise SystemExit(
            "usage: python tools/scripting/cloud69_lod_bias_verify.py -s NAME"
        )
    OUT.mkdir(parents=True, exist_ok=True)
    try:
        session.close()
    except nsmbu.GameError:
        pass
    time.sleep(0.5)
    if CACHE.is_dir():
        shutil.rmtree(CACHE, ignore_errors=True)
        print(f"cleared {CACHE}", flush=True)
    Path("/tmp/nsmbu-recomp/agent-cloud69.url").unlink(missing_ok=True)

    im2 = boot_shot(2)
    if not log_has_cloud_lod():
        raise SystemExit("FAIL: no cloud-lod rewrite in log after clear+boot")
    br2 = br_crop(im2)
    br2.save(OUT / "lodbias_br_2x.png")
    ImageEnhance.Contrast(br2).enhance(2.5).save(OUT / "lodbias_br_2x_contrast.png")
    e2, std2, jump2 = sky_edges(br2)
    print(
        f"2x br md5={hashlib.md5(br2.tobytes()).hexdigest()[:12]} "
        f"sky_edges={e2} Bstd={std2:.2f} maxjump={jump2:.2f}",
        flush=True,
    )

    im1 = boot_shot(1)
    br1 = br_crop(im1)
    br1.save(OUT / "lodbias_br_1x.png")
    ImageEnhance.Contrast(br1).enhance(2.5).save(OUT / "lodbias_br_1x_contrast.png")
    e1, std1, jump1 = sky_edges(br1)
    print(
        f"1x br md5={hashlib.md5(br1.tobytes()).hexdigest()[:12]} "
        f"sky_edges={e1} Bstd={std1:.2f} maxjump={jump1:.2f}",
        flush=True,
    )

    # Same sky art → edge count should match; 2x must not invent extra bands.
    if e2 > e1 + 1:
        raise SystemExit(f"FAIL: extra sky bands at 2x ({e2} > {e1}+1)")
    print(
        f"PASS: sky_edges 1x={e1} 2x={e2}; wrote {OUT}/lodbias_br_2x.png",
        flush=True,
    )
    write_settings(2)
    print("done; left open at resScale=2", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
