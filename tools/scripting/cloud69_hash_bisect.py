"""Magenta-probe pack hashes that paint the soft-cloud hatch ROI (#69).

Env (set before open; clear shadercache):
  NSMBU_CLOUD69_PROBE_PS=1           tint every PS except AA 50e29e89
  NSMBU_CLOUD69_PROBE_HASH=hex,hex   tint only those bases

Writes look/bisect_* under .tmp/game-verify/cloud69/look/ and prints soft mag_frac.
Leaves session cloud69 open at resScale=2.
"""
from __future__ import annotations

import os
import shutil
import sys
import time
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageEnhance

import nsmbu

session = nsmbu.session("cloud69")
PACK = "1-1"
AREA = 2
ENTRANCE = 0
GOAL = (472.0, -608.0, 3000.0)
OUT = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / "cloud69" / "look"
CACHE = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / "cloud69" / "shadercache"
SETTINGS = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / "cloud69" / "settings.ini"
LOG = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / "cloud69" / "logs" / "nsmbu.log"
BR = (0.55, 0.45, 0.95, 0.92)
SOFT = (0.45, 0.35, 0.90, 0.80)


def write_settings() -> None:
    lines: dict[str, str] = {}
    if SETTINGS.is_file():
        for raw in SETTINGS.read_text().splitlines():
            if "=" in raw and not raw.lstrip().startswith("#"):
                k, _, v = raw.partition("=")
                lines[k.strip()] = v.strip()
    lines.update(
        {
            "cheatsEnabled": "1",
            "infiniteTime": "1",
            "noclip": "0",
            "superStar": "0",
            "resScale": "2",
            "windowWidth": "2560",
            "windowHeight": "1440",
        }
    )
    SETTINGS.parent.mkdir(parents=True, exist_ok=True)
    SETTINGS.write_text(
        "# New Super Mario Bros. U settings\n"
        + "".join(f"{k}={v}\n" for k, v in sorted(lines.items()))
    )


def soft_body(im: Image.Image) -> Image.Image:
    w, h = im.size
    br = im.crop((int(BR[0] * w), int(BR[1] * h), int(BR[2] * w), int(BR[3] * h)))
    bw, bh = br.size
    return br.crop(
        (int(SOFT[0] * bw), int(SOFT[1] * bh), int(SOFT[2] * bw), int(SOFT[3] * bh))
    )


def mag_frac(im: Image.Image) -> float:
    # Medium magenta paint is ~0.55 → ~140; keep room below full 255 probes.
    a = np.asarray(im.convert("RGB"))
    return float(((a[:, :, 0] > 100) & (a[:, :, 1] < 80) & (a[:, :, 2] > 100)).mean())


def boot(tag: str) -> tuple[float, Path]:
    try:
        session.close()
    except Exception:
        pass
    time.sleep(0.4)
    shutil.rmtree(CACHE, ignore_errors=True)
    write_settings()
    OUT.mkdir(parents=True, exist_ok=True)
    print("boot", tag, {k: v for k, v in os.environ.items() if k.startswith("NSMBU_CLOUD69_")}, flush=True)
    print(session.open(PACK, area=AREA, entrance=ENTRANCE), flush=True)
    deadline = time.monotonic() + 180
    while time.monotonic() < deadline:
        st = session.status()
        full = session.exchange({"cmd": "status"})
        session.pulse(st)
        p = st.player or {}
        if (
            st.pack == PACK
            and full.get("area")
            and abs(float(p.get("x", 0))) > 50
            and float(p.get("y", 0)) < -200
        ):
            break
        time.sleep(0.25)
    else:
        raise SystemExit("timeout ready")
    session.fail_when(nsmbu.left_pack(PACK), "left pack")
    session.settings(cheatsEnabled=True, noclip=True, infiniteTime=True, superStar=False)
    session.teleport(*GOAL)
    path = OUT / f"bisect_{tag}_full.png"
    im = None
    deadline = time.monotonic() + 30
    while time.monotonic() < deadline:
        shot = session.screenshot(str(path))
        try:
            cand = Image.open(shot).convert("RGB")
        except Exception:
            time.sleep(0.15)
            continue
        if cand.size != (2560, 1440):
            time.sleep(0.15)
            continue
        a = np.asarray(cand)
        mean = a.mean(axis=(0, 1))
        bright = int(((a[:, :, 0] >= 220) & (a[:, :, 1] >= 220) & (a[:, :, 2] >= 220)).sum())
        # Magenta probes can wash white counts; accept blue-leaning TV or high magenta.
        soft = soft_body(cand)
        mf = mag_frac(soft)
        if bright >= 20000 and (mean[2] > mean[1] or mf > 0.05):
            im = cand
            print(tag, "ok bright", bright, "mean", mean.round(1), "soft_mag", round(mf, 4), flush=True)
            break
        time.sleep(0.25)
    else:
        raise SystemExit(f"{tag} bad frame")
    soft = soft_body(im)
    soft.save(OUT / f"bisect_{tag}_soft.png")
    ImageEnhance.Contrast(soft).enhance(2.5).save(OUT / f"bisect_{tag}_soft_contrast.png")
    annot = im.copy()
    d = ImageDraw.Draw(annot)
    w, h = im.size
    br = (int(BR[0] * w), int(BR[1] * h), int(BR[2] * w), int(BR[3] * h))
    bw, bh = br[2] - br[0], br[3] - br[1]
    soft_box = (
        br[0] + int(SOFT[0] * bw),
        br[1] + int(SOFT[1] * bh),
        br[0] + int(SOFT[2] * bw),
        br[1] + int(SOFT[3] * bh),
    )
    d.rectangle(br, outline=(255, 255, 0), width=3)
    d.rectangle(soft_box, outline=(255, 0, 255), width=3)
    annot.save(OUT / f"bisect_{tag}_annot.png")
    mf = mag_frac(soft)
    packs = []
    if LOG.is_file():
        for line in LOG.read_text(errors="ignore").splitlines():
            if "probe-magenta" in line and "pack " in line:
                packs.append(line.strip())
    print(tag, "soft_mag", round(mf, 4), "probe_log_lines", len(packs), flush=True)
    for line in packs[-30:]:
        print(" ", line, flush=True)
    return mf, path


def main() -> int:
    # Clear unrelated cloud69 envs so only the probe mode active for this process tree.
    for k in list(os.environ):
        if k.startswith("NSMBU_CLOUD69_") and k not in ("NSMBU_CLOUD69_PROBE_PS", "NSMBU_CLOUD69_PROBE_HASH"):
            os.environ.pop(k, None)
    if "NSMBU_CLOUD69_PROBE_HASH" in os.environ and os.environ["NSMBU_CLOUD69_PROBE_HASH"].strip():
        tag = "hash"
    elif os.environ.get("NSMBU_CLOUD69_PROBE_PS") == "1":
        tag = "allps"
    else:
        os.environ["NSMBU_CLOUD69_PROBE_PS"] = "1"
        tag = "allps"
    mf, _ = boot(tag)
    print(
        "VERDICT: soft hatch ROI magenta" if mf >= 0.05 else "VERDICT: soft hatch ROI not magenta",
        flush=True,
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
