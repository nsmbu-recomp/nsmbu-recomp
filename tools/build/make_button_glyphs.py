#!/usr/bin/env python3
"""Draw Xbox, PlayStation, and keyboard label overlays for the default badges."""

from __future__ import annotations

import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "runtime" / "glyphs"
FONT = ROOT / "vendor" / "imgui" / "misc" / "fonts" / "Roboto-Medium.ttf"
SIZE = 100
SCALE = 4


def canvas() -> Image.Image:
    return Image.new("RGBA", (SIZE * SCALE, SIZE * SCALE), (0, 0, 0, 0))


def finish(image: Image.Image) -> Image.Image:
    return image.resize((SIZE, SIZE), Image.Resampling.LANCZOS)


def draw_label(image: Image.Image, text: str) -> None:
    if not text:
        return
    if len(text) == 1:
        size = 52 * SCALE
    elif len(text) == 2:
        size = 34 * SCALE
    elif len(text) == 3:
        size = 26 * SCALE
    else:
        size = 20 * SCALE
    font = ImageFont.truetype(str(FONT), size)
    draw = ImageDraw.Draw(image)
    bbox = draw.textbbox((0, 0), text, font=font)
    tw, th = bbox[2] - bbox[0], bbox[3] - bbox[1]
    pad = 10 * SCALE
    layer = Image.new("RGBA", (tw + pad * 2, th + pad * 2), (0, 0, 0, 0))
    ImageDraw.Draw(layer).text((pad - bbox[0], pad - bbox[1]), text, font=font, fill=(0, 0, 0, 255))
    shear = 0.20
    leaned = layer.transform(
        layer.size,
        Image.Transform.AFFINE,
        (1, shear, -shear * layer.size[1] * 0.45, 0, 1, 0),
        resample=Image.Resampling.BICUBIC,
    )
    x = (image.size[0] - leaned.size[0]) // 2
    y = (image.size[1] - leaned.size[1]) // 2 - SCALE
    image.alpha_composite(leaned, (x, y))


def draw_bars(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    bar_w = 42 * SCALE
    bar_h = 6 * SCALE
    gap = 8 * SCALE
    total = bar_h * 3 + gap * 2
    x0 = (image.size[0] - bar_w) // 2
    y = (image.size[1] - total) // 2
    for _ in range(3):
        draw.rounded_rectangle((x0, y, x0 + bar_w, y + bar_h), radius=bar_h // 2, fill=(0, 0, 0, 255))
        y += bar_h + gap


def draw_cross(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    arm = 18 * SCALE
    thick = 6 * SCALE
    draw.line((cx - arm, cy - arm, cx + arm, cy + arm), fill=(0, 0, 0, 255), width=thick)
    draw.line((cx - arm, cy + arm, cx + arm, cy - arm), fill=(0, 0, 0, 255), width=thick)


def draw_circle_mark(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    rad = 16 * SCALE
    thick = 6 * SCALE
    draw.ellipse((cx - rad, cy - rad, cx + rad, cy + rad), outline=(0, 0, 0, 255), width=thick)


def draw_square_mark(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    half = 15 * SCALE
    thick = 6 * SCALE
    draw.rectangle((cx - half, cy - half, cx + half, cy + half), outline=(0, 0, 0, 255), width=thick)


def draw_triangle_mark(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = image.size[0] // 2
    top = image.size[1] // 2 - 18 * SCALE
    bot = image.size[1] // 2 + 16 * SCALE
    half = 18 * SCALE
    thick = 6 * SCALE
    draw.line((cx, top, cx - half, bot), fill=(0, 0, 0, 255), width=thick)
    draw.line((cx - half, bot, cx + half, bot), fill=(0, 0, 0, 255), width=thick)
    draw.line((cx + half, bot, cx, top), fill=(0, 0, 0, 255), width=thick)


def draw_arrow(image: Image.Image, direction: str) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    s = 16 * SCALE
    if direction == "up":
        pts = [(cx, cy - s), (cx - s, cy + s // 2), (cx + s, cy + s // 2)]
    elif direction == "down":
        pts = [(cx, cy + s), (cx - s, cy - s // 2), (cx + s, cy - s // 2)]
    elif direction == "left":
        pts = [(cx - s, cy), (cx + s // 2, cy - s), (cx + s // 2, cy + s)]
    else:
        pts = [(cx + s, cy), (cx - s // 2, cy - s), (cx - s // 2, cy + s)]
    draw.polygon(pts, fill=(0, 0, 0, 255))


def render(label: str, mark: str | None = None) -> Image.Image:
    image = canvas()
    if mark == "bars":
        draw_bars(image)
    elif mark == "cross":
        draw_cross(image)
    elif mark == "circle":
        draw_circle_mark(image)
    elif mark == "square":
        draw_square_mark(image)
    elif mark == "triangle":
        draw_triangle_mark(image)
    elif mark in ("up", "down", "left", "right"):
        draw_arrow(image, mark)
    else:
        draw_label(image, label)
    return finish(image)


def save(folder: str, name: str, image: Image.Image) -> None:
    dest = OUT / folder
    dest.mkdir(parents=True, exist_ok=True)
    image.save(dest / f"{name}.png")


def main() -> int:
    if not FONT.is_file():
        print(f"missing font {FONT}", file=sys.stderr)
        return 1

    xbox = {
        "A": ("A", None),
        "B": ("B", None),
        "X": ("X", None),
        "Y": ("Y", None),
        "LB": ("LB", None),
        "RB": ("RB", None),
        "LT": ("LT", None),
        "RT": ("RT", None),
        "Start": ("", "bars"),
        "Back": ("Back", None),
        "Guide": ("", "bars"),
        "LS": ("LS", None),
        "RS": ("RS", None),
        "DUp": ("", "up"),
        "DDown": ("", "down"),
        "DLeft": ("", "left"),
        "DRight": ("", "right"),
    }
    playstation = {
        "Cross": ("", "cross"),
        "Circle": ("", "circle"),
        "Square": ("", "square"),
        "Triangle": ("", "triangle"),
        "L1": ("L1", None),
        "R1": ("R1", None),
        "L2": ("L2", None),
        "R2": ("R2", None),
        "Options": ("", "bars"),
        "Share": ("", "bars"),
        "PS": ("PS", None),
        "L3": ("L3", None),
        "R3": ("R3", None),
        "DUp": ("", "up"),
        "DDown": ("", "down"),
        "DLeft": ("", "left"),
        "DRight": ("", "right"),
    }
    for name, (label, mark) in xbox.items():
        save("xbox", name, render(label, mark))
    for name, (label, mark) in playstation.items():
        save("playstation", name, render(label, mark))

    keyboard_labels = list("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789") + [
        "Spc", "Ent", "Tab", "Esc", "Sh", "Ctl", "Alt", "Up", "Dn", "Lt", "Rt",
        "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12",
        "Minu", "Equa", "Left", "Righ", "Back", "Semi", "Quot", "Comm", "Peri", "Slas", "Grav",
        "Home", "End", "PgUp", "PgDn", "Caps", "Dele",
    ]
    for label in keyboard_labels:
        save("keyboard", label, render(label, None))
    save("keyboard", "UpArr", render("", "up"))
    save("keyboard", "DnArr", render("", "down"))
    save("keyboard", "LtArr", render("", "left"))
    save("keyboard", "RtArr", render("", "right"))

    print(f"wrote overlays under {OUT}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
