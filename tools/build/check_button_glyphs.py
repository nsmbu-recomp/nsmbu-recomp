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
    + [f"F{n}" for n in range(1, 17)]
    + [
        "Fn", "Section", "Space", "Enter", "Tab", "Esc", "Shift", "Ctrl", "Alt", "Cmd",
        "Up", "Down", "Left", "Right", "Back", "Dele", "Caps", "Home", "End", "PgUp", "PgDn",
        "Minus", "Equal", "Slash", "Bslash", "Semi", "Quote", "Comma", "Period", "Grave",
        "LBrack", "RBrack", "Star", "Plus", "Clear",
    ],
}

WORD_LABELS = (
    "Spc", "Ent", "Sh", "Ctl", "Dn", "Lt", "Rt", "Minu", "Equa", "Righ", "Slas",
    "Quot", "Comm", "Peri", "UpArr", "DnArr", "LtArr", "RtArr",
)


def fail(message: str) -> None:
    print(f"FAIL: {message}", file=sys.stderr)
    raise SystemExit(1)


def ink_at(image: Image.Image, x: int, y: int) -> bool:
    r, g, b, a = image.getpixel((x, y))
    return a >= 16 and r < 50 and g < 50 and b < 50


def ink_box(image: Image.Image) -> tuple[int, int, int, int] | None:
    px = image.load()
    width, height = image.size
    xs: list[int] = []
    ys: list[int] = []
    for y in range(height):
        for x in range(width):
            r, g, b, a = px[x, y]
            if a >= 16 and r < 50 and g < 50 and b < 50:
                xs.append(x)
                ys.append(y)
    if not xs:
        return None
    return min(xs), min(ys), max(xs), max(ys)


def view_mark(image: Image.Image) -> bool:
    box = ink_box(image)
    if box is None:
        return False
    left, top, right, bot = box
    width = right - left + 1
    height = bot - top + 1
    if width < 28 or height < 28:
        return False
    mid_x = (left + right) // 2
    mid_y = (top + bot) // 2
    return (
        ink_at(image, left + 2, top + 2)
        and ink_at(image, right - 2, bot - 2)
        and not ink_at(image, mid_x, mid_y)
        and height * 5 >= width * 3
    )


def share_mark(image: Image.Image) -> bool:
    box = ink_box(image)
    if box is None:
        return False
    left, top, right, bot = box
    width = right - left + 1
    height = bot - top + 1
    if width < 24 or height < 24:
        return False
    return ink_at(image, right - 3, top + 3) and ink_at(image, left + 3, bot - 3)


def space_bar_mark(image: Image.Image) -> bool:
    px = image.load()
    width, height = image.size
    xs: list[int] = []
    ys: list[int] = []
    for y in range(height):
        for x in range(width):
            r, g, b, a = px[x, y]
            if a >= 16 and r < 50 and g < 50 and b < 50:
                xs.append(x)
                ys.append(y)
    if not xs:
        return False
    left, right = min(xs), max(xs)
    top, bot = min(ys), max(ys)
    if right - left < 20 or bot - top < 10:
        return False
    mid_x = (left + right) // 2
    stem_y = top + (bot - top) // 3
    bar_y = bot - max(1, (bot - top) // 6)
    open_y = top + max(1, (bot - top) // 5)
    return (
        ink_at(image, left + 1, stem_y)
        and ink_at(image, right - 1, stem_y)
        and ink_at(image, mid_x, bar_y)
        and not ink_at(image, mid_x, open_y)
    )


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
            if style == "keyboard" and name == "Space" and not space_bar_mark(image):
                fail(f"{path} is not a space-bar mark")
            if style == "xbox" and name == "Back" and not view_mark(image):
                fail(f"{path} is not the View icon")
            if style == "playstation" and name == "Share" and not share_mark(image):
                fail(f"{path} is not the Share icon")
            if style == "playstation" and name == "Share":
                options = Image.open(GLYPHS / "playstation" / "Options.png").convert("RGBA")
                if image.tobytes() == options.tobytes():
                    fail(f"{path} matches the Options bars")
            paths.append(path)
        dest = OUT / f"{style}.png"
        save_contact(paths, dest)
        print(f"{style} {len(paths)} {dest}")
    for name in WORD_LABELS:
        path = GLYPHS / "keyboard" / f"{name}.png"
        if path.is_file():
            fail(f"keyboard overlay still uses a word label: {path}")
    print(f"alternative overlays: {GLYPHS}")
    print("check_button_glyphs: ok")


if __name__ == "__main__":
    main()
