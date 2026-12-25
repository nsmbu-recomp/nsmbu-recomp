#!/usr/bin/env python3
"""Fail if stored Xbox, PlayStation, or keyboard overlays are missing or empty."""

from __future__ import annotations

import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
GLYPHS = ROOT / "runtime" / "glyphs"
OUT = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("/tmp/nsmbu-recomp/glyphs/alternatives")

EXPECTED = {
    "xbox": [
        "A", "B", "X", "Y", "LB", "RB", "LT", "RT", "Start", "Back", "Guide", "LS", "RS",
        "DUp", "DDown", "DLeft", "DRight",
    ],
    "playstation": [
        "Cross", "Circle", "Square", "Triangle", "L1", "R1", "L2", "R2", "Options", "Share",
        "PS", "L3", "R3", "DUp", "DDown", "DLeft", "DRight",
    ],
    "keyboard": list("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")
    + ["Spc", "Ent", "Tab", "Esc", "Sh", "Ctl", "Alt", "Up", "Dn", "Lt", "Rt"],
}


def fail(message: str) -> None:
    print(f"FAIL: {message}", file=sys.stderr)
    raise SystemExit(1)


def overlay_score(image: Image.Image) -> tuple[int, int, int]:
    ink = clear = opaque = 0
    px = image.load()
    width, height = image.size
    for y in range(height):
        for x in range(width):
            r, g, b, a = px[x, y]
            if a < 16:
                clear += 1
                continue
            opaque += 1
            if r < 50 and g < 50 and b < 50:
                ink += 1
    return ink, clear, opaque


def save_contact(paths: list[Path], dest: Path) -> None:
    cols = 8
    cell = 72
    rows = (len(paths) + cols - 1) // cols
    sheet = Image.new("RGBA", (cols * cell, rows * cell), (28, 28, 28, 255))
    for i, path in enumerate(paths):
        im = Image.open(path).convert("RGBA")
        im.thumbnail((cell - 8, cell - 8), Image.Resampling.LANCZOS)
        x = (i % cols) * cell + (cell - im.size[0]) // 2
        y = (i // cols) * cell + (cell - im.size[1]) // 2
        sheet.alpha_composite(im, (x, y))
    sheet.save(dest)


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    for style, names in EXPECTED.items():
        paths: list[Path] = []
        for name in names:
            path = GLYPHS / style / f"{name}.png"
            if not path.is_file():
                fail(f"missing {path}")
            image = Image.open(path).convert("RGBA")
            if image.size != (100, 100):
                fail(f"{path} is {image.size}, expected 100x100")
            ink, clear, opaque = overlay_score(image)
            if ink < 40 or clear < 4000 or opaque < 40:
                fail(f"{path} is not a dark overlay on a clear field (ink {ink}, clear {clear}, opaque {opaque})")
            if image.getpixel((2, 2))[3] > 16 or image.getpixel((97, 97))[3] > 16:
                fail(f"{path} is not transparent at the corners")
            paths.append(path)
        dest = OUT / f"{style}.png"
        save_contact(paths, dest)
        print(f"{style} {len(paths)} {dest}")
    print(f"alternative overlays: {GLYPHS}")
    print("check_button_glyphs: ok")


if __name__ == "__main__":
    main()
