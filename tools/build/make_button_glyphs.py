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


def draw_label(image: Image.Image, text: str, heavy: bool = False) -> None:
    if not text:
        return
    if len(text) == 1:
        size = (56 if heavy else 52) * SCALE
    elif len(text) == 2:
        size = 42 * SCALE
    elif len(text) == 3:
        size = (30 if heavy else 26) * SCALE
    else:
        size = 20 * SCALE
    font = ImageFont.truetype(str(FONT), size)
    draw = ImageDraw.Draw(image)
    stroke = SCALE // 2 if heavy or len(text) == 2 else 0
    bbox = draw.textbbox((0, 0), text, font=font, stroke_width=stroke)
    tw, th = bbox[2] - bbox[0], bbox[3] - bbox[1]
    pad = 10 * SCALE
    layer = Image.new("RGBA", (tw + pad * 2, th + pad * 2), (0, 0, 0, 0))
    ImageDraw.Draw(layer).text(
        (pad - bbox[0], pad - bbox[1]),
        text,
        font=font,
        fill=(0, 0, 0, 255),
        stroke_width=stroke,
        stroke_fill=(0, 0, 0, 255),
    )
    x = (image.size[0] - layer.size[0]) // 2
    y = (image.size[1] - layer.size[1]) // 2 - SCALE
    image.alpha_composite(layer, (x, y))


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


def draw_view(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    thick = 6 * SCALE
    rad = 4 * SCALE
    back = (cx - 24 * SCALE, cy - 22 * SCALE, cx + 8 * SCALE, cy + 10 * SCALE)
    front = (cx - 8 * SCALE, cy - 10 * SCALE, cx + 24 * SCALE, cy + 22 * SCALE)
    draw.rounded_rectangle(back, radius=rad, outline=INK, width=thick)
    punch = Image.new("L", image.size, 0)
    ImageDraw.Draw(punch).rounded_rectangle(
        (front[0] + thick, front[1] + thick, front[2] - thick, front[3] - thick),
        radius=max(1, rad - thick // 2),
        fill=255,
    )
    image.paste(Image.new("RGBA", image.size, (0, 0, 0, 0)), mask=punch)
    draw.rounded_rectangle(front, radius=rad, outline=INK, width=thick)


def draw_share(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    thick = 6 * SCALE
    rad = 4 * SCALE
    x0, y0 = cx - 22 * SCALE, cy - 6 * SCALE
    x1, y1 = cx + 10 * SCALE, cy + 26 * SCALE
    draw.rounded_rectangle((x0, y0, x1, y1), radius=rad, outline=INK, width=thick)
    punch = Image.new("L", image.size, 0)
    ImageDraw.Draw(punch).rectangle(
        (x1 - 14 * SCALE, y0 - 2 * SCALE, x1 + 4 * SCALE, y0 + 16 * SCALE),
        fill=255,
    )
    image.paste(Image.new("RGBA", image.size, (0, 0, 0, 0)), mask=punch)
    draw.line((cx - 4 * SCALE, cy + 8 * SCALE, cx + 20 * SCALE, cy - 16 * SCALE), fill=INK, width=thick)
    draw.polygon(
        [
            (cx + 22 * SCALE, cy - 20 * SCALE),
            (cx + 8 * SCALE, cy - 18 * SCALE),
            (cx + 20 * SCALE, cy - 6 * SCALE),
        ],
        fill=INK,
    )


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


INK = (0, 0, 0, 255)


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
    draw.polygon(pts, fill=INK)


def draw_key_arrow(image: Image.Image, direction: str) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    shaft = 7 * SCALE
    head = 16 * SCALE
    reach = 22 * SCALE
    if direction == "left":
        draw.polygon(
            [(cx - reach, cy), (cx - reach + head, cy - head), (cx - reach + head, cy + head)],
            fill=INK,
        )
        draw.rectangle((cx - reach + head - SCALE, cy - shaft, cx + reach, cy + shaft), fill=INK)
    elif direction == "right":
        draw.polygon(
            [(cx + reach, cy), (cx + reach - head, cy - head), (cx + reach - head, cy + head)],
            fill=INK,
        )
        draw.rectangle((cx - reach, cy - shaft, cx + reach - head + SCALE, cy + shaft), fill=INK)
    elif direction == "up":
        draw.polygon(
            [(cx, cy - reach), (cx - head, cy - reach + head), (cx + head, cy - reach + head)],
            fill=INK,
        )
        draw.rectangle((cx - shaft, cy - reach + head - SCALE, cx + shaft, cy + reach), fill=INK)
    else:
        draw.polygon(
            [(cx, cy + reach), (cx - head, cy + reach - head), (cx + head, cy + reach - head)],
            fill=INK,
        )
        draw.rectangle((cx - shaft, cy - reach, cx + shaft, cy + reach - head + SCALE), fill=INK)


def draw_slash(image: Image.Image, back: bool = False) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    reach = 20 * SCALE
    thick = 8 * SCALE
    if back:
        draw.line((cx - reach, cy - reach, cx + reach, cy + reach), fill=INK, width=thick)
    else:
        draw.line((cx + reach, cy - reach, cx - reach, cy + reach), fill=INK, width=thick)


def draw_minus(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    draw.rounded_rectangle(
        (cx - 20 * SCALE, cy - 4 * SCALE, cx + 20 * SCALE, cy + 4 * SCALE),
        radius=4 * SCALE,
        fill=INK,
    )


def draw_equal(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    for dy in (-8 * SCALE, 8 * SCALE):
        draw.rounded_rectangle(
            (cx - 18 * SCALE, cy + dy - 3 * SCALE, cx + 18 * SCALE, cy + dy + 3 * SCALE),
            radius=3 * SCALE,
            fill=INK,
        )


def draw_plus_mark(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    draw.rounded_rectangle(
        (cx - 18 * SCALE, cy - 4 * SCALE, cx + 18 * SCALE, cy + 4 * SCALE),
        radius=4 * SCALE,
        fill=INK,
    )
    draw.rounded_rectangle(
        (cx - 4 * SCALE, cy - 18 * SCALE, cx + 4 * SCALE, cy + 18 * SCALE),
        radius=4 * SCALE,
        fill=INK,
    )


def draw_star(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    thick = 7 * SCALE
    reach = 18 * SCALE
    draw.line((cx - reach, cy, cx + reach, cy), fill=INK, width=thick)
    draw.line((cx, cy - reach, cx, cy + reach), fill=INK, width=thick)
    draw.line((cx - 13 * SCALE, cy - 13 * SCALE, cx + 13 * SCALE, cy + 13 * SCALE), fill=INK, width=thick)
    draw.line((cx - 13 * SCALE, cy + 13 * SCALE, cx + 13 * SCALE, cy - 13 * SCALE), fill=INK, width=thick)


def draw_dot(image: Image.Image, y_off: int = 0, radius: int = 7) -> None:
    draw = ImageDraw.Draw(image)
    cx = image.size[0] // 2
    cy = image.size[1] // 2 + y_off
    rad = radius * SCALE
    draw.ellipse((cx - rad, cy - rad, cx + rad, cy + rad), fill=INK)


def draw_comma(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = image.size[0] // 2
    cy = image.size[1] // 2
    rad = 7 * SCALE
    draw.ellipse((cx - rad, cy - rad - 4 * SCALE, cx + rad, cy + rad - 4 * SCALE), fill=INK)
    draw.polygon(
        [
            (cx - 2 * SCALE, cy + 2 * SCALE),
            (cx + 7 * SCALE, cy + 2 * SCALE),
            (cx + 1 * SCALE, cy + 18 * SCALE),
            (cx - 6 * SCALE, cy + 16 * SCALE),
        ],
        fill=INK,
    )


def draw_semi(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = image.size[0] // 2
    cy = image.size[1] // 2
    rad = 6 * SCALE
    draw.ellipse((cx - rad, cy - 20 * SCALE, cx + rad, cy - 8 * SCALE), fill=INK)
    draw.ellipse((cx - rad, cy - 2 * SCALE, cx + rad, cy + 10 * SCALE), fill=INK)
    draw.polygon(
        [
            (cx - 2 * SCALE, cy + 8 * SCALE),
            (cx + 6 * SCALE, cy + 8 * SCALE),
            (cx, cy + 20 * SCALE),
            (cx - 6 * SCALE, cy + 18 * SCALE),
        ],
        fill=INK,
    )


def draw_quote(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = image.size[0] // 2
    cy = image.size[1] // 2
    draw.rounded_rectangle(
        (cx - 5 * SCALE, cy - 20 * SCALE, cx + 6 * SCALE, cy + 2 * SCALE),
        radius=5 * SCALE,
        fill=INK,
    )
    draw.polygon(
        [
            (cx - 4 * SCALE, cy),
            (cx + 6 * SCALE, cy),
            (cx + 2 * SCALE, cy + 16 * SCALE),
            (cx - 6 * SCALE, cy + 14 * SCALE),
        ],
        fill=INK,
    )


def draw_grave(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = image.size[0] // 2
    cy = image.size[1] // 2
    draw.polygon(
        [
            (cx + 8 * SCALE, cy - 18 * SCALE),
            (cx + 16 * SCALE, cy - 12 * SCALE),
            (cx - 4 * SCALE, cy + 8 * SCALE),
            (cx - 12 * SCALE, cy + 2 * SCALE),
        ],
        fill=INK,
    )


def draw_bracket(image: Image.Image, right: bool = False) -> None:
    draw = ImageDraw.Draw(image)
    cx = image.size[0] // 2
    cy = image.size[1] // 2
    thick = 6 * SCALE
    top = cy - 20 * SCALE
    bot = cy + 20 * SCALE
    if right:
        x = cx + 8 * SCALE
        draw.rectangle((x - 10 * SCALE, top, x, top + thick), fill=INK)
        draw.rectangle((x - thick, top, x, bot), fill=INK)
        draw.rectangle((x - 10 * SCALE, bot - thick, x, bot), fill=INK)
    else:
        x = cx - 8 * SCALE
        draw.rectangle((x, top, x + 10 * SCALE, top + thick), fill=INK)
        draw.rectangle((x, top, x + thick, bot), fill=INK)
        draw.rectangle((x, bot - thick, x + 10 * SCALE, bot), fill=INK)


def draw_space(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    thick = 7 * SCALE
    half_w = 24 * SCALE
    top = cy - 10 * SCALE
    bot = cy + 12 * SCALE
    left = cx - half_w
    right = cx + half_w
    draw.rectangle((left, top, left + thick, bot), fill=INK)
    draw.rectangle((right - thick, top, right, bot), fill=INK)
    draw.rectangle((left, bot - thick, right, bot), fill=INK)


def draw_enter(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    thick = 6 * SCALE
    draw.line((cx + 16 * SCALE, cy - 16 * SCALE, cx + 16 * SCALE, cy + 8 * SCALE), fill=INK, width=thick)
    draw.line((cx + 16 * SCALE, cy + 8 * SCALE, cx - 10 * SCALE, cy + 8 * SCALE), fill=INK, width=thick)
    draw.polygon(
        [
            (cx - 20 * SCALE, cy + 8 * SCALE),
            (cx - 6 * SCALE, cy - 4 * SCALE),
            (cx - 6 * SCALE, cy + 20 * SCALE),
        ],
        fill=INK,
    )


def draw_tab(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    thick = 6 * SCALE
    draw.line((cx - 18 * SCALE, cy, cx + 8 * SCALE, cy), fill=INK, width=thick)
    draw.polygon(
        [
            (cx + 18 * SCALE, cy),
            (cx + 4 * SCALE, cy - 12 * SCALE),
            (cx + 4 * SCALE, cy + 12 * SCALE),
        ],
        fill=INK,
    )
    draw.rectangle((cx + 18 * SCALE, cy - 16 * SCALE, cx + 24 * SCALE, cy + 16 * SCALE), fill=INK)


def draw_esc(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    thick = 6 * SCALE
    draw.polygon(
        [
            (cx - 22 * SCALE, cy),
            (cx - 8 * SCALE, cy - 12 * SCALE),
            (cx - 8 * SCALE, cy + 12 * SCALE),
        ],
        fill=INK,
    )
    draw.rectangle((cx - 8 * SCALE, cy - 3 * SCALE, cx + 10 * SCALE, cy + 3 * SCALE), fill=INK)
    draw.rectangle((cx + 12 * SCALE, cy - 16 * SCALE, cx + 18 * SCALE, cy + 16 * SCALE), fill=INK)


def draw_shift(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    draw.polygon(
        [
            (cx, cy - 22 * SCALE),
            (cx - 20 * SCALE, cy + 2 * SCALE),
            (cx - 8 * SCALE, cy + 2 * SCALE),
            (cx - 8 * SCALE, cy + 20 * SCALE),
            (cx + 8 * SCALE, cy + 20 * SCALE),
            (cx + 8 * SCALE, cy + 2 * SCALE),
            (cx + 20 * SCALE, cy + 2 * SCALE),
        ],
        fill=INK,
    )


def draw_ctrl(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    thick = 7 * SCALE
    draw.line((cx - 18 * SCALE, cy + 8 * SCALE, cx, cy - 14 * SCALE), fill=INK, width=thick)
    draw.line((cx, cy - 14 * SCALE, cx + 18 * SCALE, cy + 8 * SCALE), fill=INK, width=thick)


def draw_alt(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    thick = 6 * SCALE
    draw.line((cx - 20 * SCALE, cy - 10 * SCALE, cx - 8 * SCALE, cy - 10 * SCALE), fill=INK, width=thick)
    draw.line((cx - 8 * SCALE, cy - 10 * SCALE, cx + 6 * SCALE, cy + 12 * SCALE), fill=INK, width=thick)
    draw.line((cx + 6 * SCALE, cy + 12 * SCALE, cx + 20 * SCALE, cy + 12 * SCALE), fill=INK, width=thick)
    draw.line((cx + 8 * SCALE, cy - 10 * SCALE, cx + 20 * SCALE, cy - 10 * SCALE), fill=INK, width=thick)


def draw_cmd(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    rad = 8 * SCALE
    thick = 5 * SCALE
    for dx, dy in ((-10, -10), (10, -10), (-10, 10), (10, 10)):
        x = cx + dx * SCALE
        y = cy + dy * SCALE
        draw.ellipse((x - rad, y - rad, x + rad, y + rad), outline=INK, width=thick)


def draw_back(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    thick = 6 * SCALE
    draw.rounded_rectangle(
        (cx - 22 * SCALE, cy - 14 * SCALE, cx + 20 * SCALE, cy + 14 * SCALE),
        radius=4 * SCALE,
        outline=INK,
        width=thick,
    )
    draw.polygon(
        [
            (cx - 12 * SCALE, cy),
            (cx + 2 * SCALE, cy - 8 * SCALE),
            (cx + 2 * SCALE, cy + 8 * SCALE),
        ],
        fill=INK,
    )
    draw.rectangle((cx + 2 * SCALE, cy - 3 * SCALE, cx + 12 * SCALE, cy + 3 * SCALE), fill=INK)


def draw_dele(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    thick = 6 * SCALE
    draw.rounded_rectangle(
        (cx - 20 * SCALE, cy - 14 * SCALE, cx + 22 * SCALE, cy + 14 * SCALE),
        radius=4 * SCALE,
        outline=INK,
        width=thick,
    )
    draw.polygon(
        [
            (cx + 12 * SCALE, cy),
            (cx - 2 * SCALE, cy - 8 * SCALE),
            (cx - 2 * SCALE, cy + 8 * SCALE),
        ],
        fill=INK,
    )
    draw.rectangle((cx - 12 * SCALE, cy - 3 * SCALE, cx - 2 * SCALE, cy + 3 * SCALE), fill=INK)


def draw_caps(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    draw.polygon(
        [
            (cx, cy - 24 * SCALE),
            (cx - 18 * SCALE, cy - 2 * SCALE),
            (cx - 7 * SCALE, cy - 2 * SCALE),
            (cx - 7 * SCALE, cy + 12 * SCALE),
            (cx + 7 * SCALE, cy + 12 * SCALE),
            (cx + 7 * SCALE, cy - 2 * SCALE),
            (cx + 18 * SCALE, cy - 2 * SCALE),
        ],
        fill=INK,
    )
    draw.rounded_rectangle(
        (cx - 14 * SCALE, cy + 18 * SCALE, cx + 14 * SCALE, cy + 24 * SCALE),
        radius=2 * SCALE,
        fill=INK,
    )


def draw_home(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    draw.polygon(
        [
            (cx, cy - 22 * SCALE),
            (cx - 22 * SCALE, cy - 2 * SCALE),
            (cx + 22 * SCALE, cy - 2 * SCALE),
        ],
        fill=INK,
    )
    draw.rectangle((cx - 14 * SCALE, cy - 2 * SCALE, cx - 5 * SCALE, cy + 20 * SCALE), fill=INK)
    draw.rectangle((cx + 5 * SCALE, cy - 2 * SCALE, cx + 14 * SCALE, cy + 20 * SCALE), fill=INK)
    draw.rectangle((cx - 14 * SCALE, cy - 2 * SCALE, cx + 14 * SCALE, cy + 6 * SCALE), fill=INK)


def draw_end(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    thick = 6 * SCALE
    draw.line((cx - 18 * SCALE, cy, cx + 4 * SCALE, cy), fill=INK, width=thick)
    draw.polygon(
        [
            (cx + 12 * SCALE, cy),
            (cx - 2 * SCALE, cy - 12 * SCALE),
            (cx - 2 * SCALE, cy + 12 * SCALE),
        ],
        fill=INK,
    )
    draw.rectangle((cx + 16 * SCALE, cy - 18 * SCALE, cx + 24 * SCALE, cy + 18 * SCALE), fill=INK)


def draw_page(image: Image.Image, up: bool) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    thick = 5 * SCALE
    if up:
        draw.polygon(
            [
                (cx, cy - 24 * SCALE),
                (cx - 12 * SCALE, cy - 8 * SCALE),
                (cx + 12 * SCALE, cy - 8 * SCALE),
            ],
            fill=INK,
        )
        draw.rounded_rectangle(
            (cx - 14 * SCALE, cy - 2 * SCALE, cx + 14 * SCALE, cy + 22 * SCALE),
            radius=3 * SCALE,
            outline=INK,
            width=thick,
        )
    else:
        draw.rounded_rectangle(
            (cx - 14 * SCALE, cy - 22 * SCALE, cx + 14 * SCALE, cy + 2 * SCALE),
            radius=3 * SCALE,
            outline=INK,
            width=thick,
        )
        draw.polygon(
            [
                (cx, cy + 24 * SCALE),
                (cx - 12 * SCALE, cy + 8 * SCALE),
                (cx + 12 * SCALE, cy + 8 * SCALE),
            ],
            fill=INK,
        )


def draw_clear(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    thick = 6 * SCALE
    draw.ellipse((cx - 18 * SCALE, cy - 18 * SCALE, cx + 18 * SCALE, cy + 18 * SCALE), outline=INK, width=thick)
    draw.line((cx - 8 * SCALE, cy - 8 * SCALE, cx + 8 * SCALE, cy + 8 * SCALE), fill=INK, width=thick)
    draw.line((cx - 8 * SCALE, cy + 8 * SCALE, cx + 8 * SCALE, cy - 8 * SCALE), fill=INK, width=thick)


def draw_fn(image: Image.Image) -> None:
    draw = ImageDraw.Draw(image)
    cx = cy = image.size[0] // 2
    rad = 20 * SCALE
    thick = 5 * SCALE
    draw.ellipse((cx - rad, cy - rad, cx + rad, cy + rad), outline=INK, width=thick)
    draw.ellipse((cx - 8 * SCALE, cy - rad, cx + 8 * SCALE, cy + rad), outline=INK, width=thick)
    draw.arc((cx - rad, cy - 10 * SCALE, cx + rad, cy + 10 * SCALE), 200, 340, fill=INK, width=thick)
    draw.arc((cx - rad, cy - 10 * SCALE, cx + rad, cy + 10 * SCALE), 20, 160, fill=INK, width=thick)


def render(label: str, mark: str | None = None) -> Image.Image:
    image = canvas()
    if mark == "bars":
        draw_bars(image)
    elif mark == "view":
        draw_view(image)
    elif mark == "share":
        draw_share(image)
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
    elif mark in ("key-up", "key-down", "key-left", "key-right"):
        draw_key_arrow(image, mark[4:])
    elif mark == "slash":
        draw_slash(image)
    elif mark == "bslash":
        draw_slash(image, back=True)
    elif mark == "minus":
        draw_minus(image)
    elif mark == "equal":
        draw_equal(image)
    elif mark == "plus":
        draw_plus_mark(image)
    elif mark == "star":
        draw_star(image)
    elif mark == "period":
        draw_dot(image)
    elif mark == "comma":
        draw_comma(image)
    elif mark == "semi":
        draw_semi(image)
    elif mark == "quote":
        draw_quote(image)
    elif mark == "grave":
        draw_grave(image)
    elif mark == "lbrack":
        draw_bracket(image)
    elif mark == "rbrack":
        draw_bracket(image, right=True)
    elif mark == "space":
        draw_space(image)
    elif mark == "enter":
        draw_enter(image)
    elif mark == "tab":
        draw_tab(image)
    elif mark == "esc":
        draw_esc(image)
    elif mark == "shift":
        draw_shift(image)
    elif mark == "ctrl":
        draw_ctrl(image)
    elif mark == "alt":
        draw_alt(image)
    elif mark == "cmd":
        draw_cmd(image)
    elif mark == "back":
        draw_back(image)
    elif mark == "dele":
        draw_dele(image)
    elif mark == "caps":
        draw_caps(image)
    elif mark == "home":
        draw_home(image)
    elif mark == "end":
        draw_end(image)
    elif mark == "pgup":
        draw_page(image, up=True)
    elif mark == "pgdn":
        draw_page(image, up=False)
    elif mark == "clear":
        draw_clear(image)
    elif mark == "fn":
        draw_fn(image)
    else:
        draw_label(image, label, heavy=mark == "heavy")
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
        "Back": ("", "view"),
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
        "Share": ("", "share"),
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

    keyboard = {ch: (ch, "heavy") for ch in "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"}
    keyboard.update({f"F{n}": (f"F{n}", "heavy") for n in range(1, 17)})
    keyboard.update(
        {
            "Fn": ("", "fn"),
            "Section": ("§", "heavy"),
            "Space": ("", "space"),
            "Enter": ("", "enter"),
            "Tab": ("", "tab"),
            "Esc": ("", "esc"),
            "Shift": ("", "shift"),
            "Ctrl": ("", "ctrl"),
            "Alt": ("", "alt"),
            "Cmd": ("", "cmd"),
            "Up": ("", "key-up"),
            "Down": ("", "key-down"),
            "Left": ("", "key-left"),
            "Right": ("", "key-right"),
            "Back": ("", "back"),
            "Dele": ("", "dele"),
            "Caps": ("", "caps"),
            "Home": ("", "home"),
            "End": ("", "end"),
            "PgUp": ("", "pgup"),
            "PgDn": ("", "pgdn"),
            "Minus": ("", "minus"),
            "Equal": ("", "equal"),
            "Slash": ("", "slash"),
            "Bslash": ("", "bslash"),
            "Semi": ("", "semi"),
            "Quote": ("", "quote"),
            "Comma": ("", "comma"),
            "Period": ("", "period"),
            "Grave": ("", "grave"),
            "LBrack": ("", "lbrack"),
            "RBrack": ("", "rbrack"),
            "Star": ("", "star"),
            "Plus": ("", "plus"),
            "Clear": ("", "clear"),
        }
    )
    for name, (label, mark) in keyboard.items():
        save("keyboard", name, render(label, mark))

    print(f"wrote overlays under {OUT}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
