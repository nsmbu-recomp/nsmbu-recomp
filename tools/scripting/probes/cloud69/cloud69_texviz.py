"""Dump soft-cloud PS0/PS1/PS2 visualizations into the lookbook folder.

Rebuilds once per unit with NSMBU_CLOUD69_TEXVIZ=0|1|2, boots cloud69 at 1440p,
writes look/tex_ps{0,1,2}_*.png. Restores normal shaders afterward (no TEXVIZ).

    timeout 600 nsmbu-agent py -s cloud69 probes/cloud69/cloud69_texviz.py
"""

import os
import shutil
import subprocess
from pathlib import Path

from PIL import Image, ImageEnhance

import nsmbu

from _cloud69 import BR, GOAL, PACK, SIZE, boot, look_dir

ROOT = Path(nsmbu.ROOT)
OUT = look_dir()
CACHE = ROOT / "nsmbu" / "sessions" / nsmbu.name() / "shadercache"


def rebuild(viz: str | None):
    env = os.environ.copy()
    if viz is None:
        env.pop("NSMBU_CLOUD69_TEXVIZ", None)
    else:
        env["NSMBU_CLOUD69_TEXVIZ"] = viz
    print(f"rebuild (game will use TEXVIZ={viz!r})", flush=True)
    subprocess.check_call(["just", "build"], cwd=ROOT, env=os.environ)


def boot_and_crop(tag: str):
    boot()
    try:
        nsmbu.close()
    except nsmbu.GameError:
        pass
    shutil.rmtree(CACHE, ignore_errors=True)
    print(nsmbu.open(PACK, area=2, entrance=0), flush=True)
    nsmbu.wait_course(pack=PACK)
    nsmbu.fail_when(nsmbu.left_pack(PACK), "left pack")
    nsmbu.fly_cheats()
    nsmbu.teleport(*GOAL)
    nsmbu.wait_frames(120)
    path = OUT / f"tex_{tag}_full.png"
    written = nsmbu.screenshot(str(path), size=SIZE, timeout=15)
    im = Image.open(written).convert("RGB")
    w, h = im.size
    br = im.crop((int(BR[0] * w), int(BR[1] * h), int(BR[2] * w), int(BR[3] * h)))
    br.save(OUT / f"tex_{tag}_br.png")
    ImageEnhance.Contrast(br).enhance(2.5).save(OUT / f"tex_{tag}_br_contrast.png")
    print(f"wrote tex_{tag}_br.png", flush=True)


rebuild(None)
labels = {
    "0": "ps0_atlas",
    "1": "ps1",
    "2": "ps2",
}
for viz, tag in labels.items():
    os.environ["NSMBU_CLOUD69_TEXVIZ"] = viz
    boot_and_crop(tag)
os.environ.pop("NSMBU_CLOUD69_TEXVIZ", None)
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