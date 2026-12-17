"""Binary-search which pack paints soft-cloud midtones (medium magenta, #69).

Skips HUD pack 2802e519. Leaves the winning hash painted and the game open.

    timeout 900 python tools/scripting/cloud69_soft_bisect.py -s cloud69
"""

from __future__ import annotations

import os
import shutil
import sys
import time
from pathlib import Path

import numpy as np
from PIL import Image, ImageEnhance

import nsmbu

session = nsmbu.session("cloud69")
PACK = "1-1"
GOAL = (472.0, -608.0, 3000.0)
OUT = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / "cloud69" / "look"
CACHE = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / "cloud69" / "shadercache"
SETTINGS = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / "cloud69" / "settings.ini"
LOG = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / "cloud69" / "logs" / "nsmbu.log"
BR = (0.55, 0.45, 0.95, 0.92)
SOFT = (0.45, 0.35, 0.90, 0.80)
HUD = "2802e519ac163806"
AA = "50e29e8929cea348"

# From prior all-PS capture; HUD/AA excluded at runtime too.
SEEDS = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / "cloud69" / "look" / "bisect_allps_packs.txt"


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
    a = np.asarray(im.convert("RGB"))
    return float(((a[:, :, 0] > 100) & (a[:, :, 1] < 80) & (a[:, :, 2] > 100)).mean())


def load_seeds() -> list[str]:
    packs = []
    if SEEDS.is_file():
        for line in SEEDS.read_text().splitlines():
            h = line.strip().lower()
            if h and h not in (HUD, AA):
                packs.append(h)
    if not packs:
        raise SystemExit(f"no seeds in {SEEDS}; run PROBE_PS=1 once first")
    return packs


def boot(tag: str, hashes: list[str]) -> float:
    for k in list(os.environ):
        if k.startswith("NSMBU_CLOUD69_"):
            os.environ.pop(k, None)
    os.environ["NSMBU_CLOUD69_PROBE_HASH"] = ",".join(hashes)
    try:
        session.close()
    except Exception:
        pass
    time.sleep(0.4)
    shutil.rmtree(CACHE, ignore_errors=True)
    write_settings()
    OUT.mkdir(parents=True, exist_ok=True)
    print(f"boot {tag} n={len(hashes)} hashes={','.join(hashes[:6])}{'...' if len(hashes)>6 else ''}", flush=True)
    print(session.open(PACK, area=2, entrance=0), flush=True)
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
    session.settings(cheatsEnabled=True, noclip=True, infiniteTime=True, superStar=False)
    session.teleport(*GOAL)
    time.sleep(2.0)
    # Wait until probe rewrite hit at least one pack (or timeout).
    for _ in range(80):
        t = LOG.read_text() if LOG.is_file() else ""
        if "probe-magenta" in t:
            break
        time.sleep(0.25)
    path = OUT / f"softbisect_{tag}_full.png"
    im = None
    deadline = time.monotonic() + 25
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
        im = cand
        break
    if im is None:
        raise SystemExit(f"{tag} no shot")
    soft = soft_body(im)
    soft.save(OUT / f"softbisect_{tag}_soft.png")
    ImageEnhance.Contrast(soft).enhance(2.5).save(OUT / f"softbisect_{tag}_soft_contrast.png")
    mf = mag_frac(soft)
    print(f"{tag} soft_mag={mf:.4f}", flush=True)
    (OUT / f"softbisect_{tag}_hashes.txt").write_text("\n".join(hashes) + "\n")
    return mf


def main(argv) -> int:
    if argv:
        raise SystemExit("usage: python tools/scripting/cloud69_soft_bisect.py -s NAME")
    packs = load_seeds()
    print(f"seeds={len(packs)} (excluded HUD/AA)", flush=True)
    # Confirm the full set paints soft ROI.
    mf = boot("all", packs)
    if mf < 0.05:
        print("VERDICT: soft ROI not magenta even with all non-HUD packs — stop", flush=True)
        return 1
    cur = packs
    round_i = 0
    while len(cur) > 1:
        round_i += 1
        mid = (len(cur) + 1) // 2
        a, b = cur[:mid], cur[mid:]
        mf_a = boot(f"r{round_i}A", a)
        if mf_a >= 0.05:
            cur = a
            print(f"keep A ({len(cur)})", flush=True)
            continue
        mf_b = boot(f"r{round_i}B", b)
        if mf_b >= 0.05:
            cur = b
            print(f"keep B ({len(cur)})", flush=True)
            continue
        print("VERDICT: neither half painted soft ROI — ambiguous", flush=True)
        return 2
    winner = cur[0]
    mf = boot("winner", [winner])
    print(f"WINNER {winner} soft_mag={mf:.4f}", flush=True)
    print("LOOK AT THE TV: that pack is medium magenta. Soft clouds?", flush=True)
    print("left open at resScale=2", flush=True)
    return 0 if mf >= 0.05 else 3


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
