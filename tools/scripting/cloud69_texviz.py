"""Dump soft-cloud PS0/PS1/PS2 visualizations into the lookbook folder.

Rebuilds once per unit with NSMBU_CLOUD69_TEXVIZ=0|1|2, boots cloud69 at 1440p,
writes look/tex_ps{0,1,2}_*.png. Restores normal shaders afterward (no TEXVIZ).

    timeout 600 python tools/scripting/cloud69_texviz.py -s cloud69
"""

import os
import shutil
import subprocess
import sys
import time
from pathlib import Path

from PIL import Image, ImageEnhance

import nsmbu

session = nsmbu.session("cloud69")
ROOT = Path(nsmbu.ROOT)
OUT = ROOT / ".tmp" / "game-verify" / "cloud69" / "look"
CACHE = ROOT / "nsmbu" / "sessions" / "cloud69" / "shadercache"
SETTINGS = ROOT / "nsmbu" / "sessions" / "cloud69" / "settings.ini"
GOAL = (472.0, -608.0, 3000.0)
PACK = "1-1"
BR = (0.55, 0.45, 0.95, 0.92)


def write_settings():
    lines = {
        "cheatsEnabled": "1",
        "infiniteTime": "1",
        "noclip": "0",
        "superStar": "0",
        "resScale": "2",
        "windowWidth": "2560",
        "windowHeight": "1440",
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


def rebuild(viz: str | None):
    env = os.environ.copy()
    if viz is None:
        env.pop("NSMBU_CLOUD69_TEXVIZ", None)
    else:
        env["NSMBU_CLOUD69_TEXVIZ"] = viz
    # Touch header so ninja rebuilds shaders.cpp consumers; env is read at rewrite time
    # from the *running* process, so we set it for the game launch, not the build.
    print(f"rebuild (game will use TEXVIZ={viz!r})", flush=True)
    subprocess.check_call(["just", "build"], cwd=ROOT, env=os.environ)


def boot_and_crop(tag: str):
    write_settings()
    try:
        session.close()
    except nsmbu.GameError:
        pass
    time.sleep(0.4)
    shutil.rmtree(CACHE, ignore_errors=True)
    # Launch with TEXVIZ in the game environment via nsmbu — set os.environ for child.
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
    OUT.mkdir(parents=True, exist_ok=True)
    path = OUT / f"tex_{tag}_full.png"
    im = None
    for _ in range(80):
        shot = session.screenshot(str(path))
        try:
            im = Image.open(shot).convert("RGB")
            if im.size == (2560, 1440):
                break
        except Exception:
            pass
        time.sleep(0.15)
    if im is None or im.size != (2560, 1440):
        raise SystemExit(f"bad shot {tag}")
    w, h = im.size
    br = im.crop((int(BR[0] * w), int(BR[1] * h), int(BR[2] * w), int(BR[3] * h)))
    br.save(OUT / f"tex_{tag}_br.png")
    ImageEnhance.Contrast(br).enhance(2.5).save(OUT / f"tex_{tag}_br_contrast.png")
    print(f"wrote tex_{tag}_br.png", flush=True)


def main(argv):
    if argv:
        raise SystemExit("usage: python tools/scripting/cloud69_texviz.py -s NAME")
    # Rebuild once so TEXVIZ rewrite code is in the binary; then relaunch per unit.
    rebuild(None)
    labels = {
        "0": "ps0_atlas",
        "1": "ps1",
        "2": "ps2",
    }
    for viz, tag in labels.items():
        os.environ["NSMBU_CLOUD69_TEXVIZ"] = viz
        # Game process inherits this env on open().
        boot_and_crop(tag)
    os.environ.pop("NSMBU_CLOUD69_TEXVIZ", None)
    # One more boot without viz so the session is left normal.
    boot_and_crop("normal")
    (OUT / "TEXVIZ.txt").write_text(
        "tex_ps0_atlas_br.png — soft-cloud BC atlas sample only (PS0)\n"
        "tex_ps1_br.png — soft-cloud PS1 (grayscale from .x)\n"
        "tex_ps2_br.png — soft-cloud PS2 color\n"
        "tex_normal_br.png — normal lit soft cloud (control)\n"
        "If banding/grid shows in ps0_atlas, the atlas path is the bug.\n"
        "If only in normal / ps1 / ps2, the bug is lighting or compositing.\n"
    )
    print(f"wrote {OUT}/TEXVIZ.txt", flush=True)
    print("done; left open at resScale=2 without TEXVIZ", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
