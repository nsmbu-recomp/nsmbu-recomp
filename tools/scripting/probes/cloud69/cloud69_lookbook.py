"""Dump a labeled #69 lookbook for human review.

Writes under .tmp/game-verify/cloud69/look/:
  full_1440.png          — full TV frame at resScale=2
  full_720.png           — full TV frame at resScale=1 (reboots)
  br_1440 / br_720       — BR soft-cloud crop
  sky_gap_*              — horizontal-strip region
  soft_body_*            — soft cloud interior
  side_br.png            — 720 | 1440→720 BR
  side_sky.png / side_soft.png
  annotated_1440.png     — boxes naming the regions
  README.txt             — what to look at

    timeout 420 nsmbu-agent py -s cloud69 probes/cloud69/cloud69_lookbook.py
"""

from PIL import Image, ImageDraw, ImageEnhance

import nsmbu

from _cloud69 import BR, GOAL, boot_scale, open_course_scale, look_dir

OUT = look_dir()
SKY = (0.05, 0.15, 0.40, 0.55)
SOFT = (0.45, 0.35, 0.90, 0.80)


def boot_shot(scale: int) -> Image.Image:
    open_course_scale(scale)
    nsmbu.fly_cheats()
    nsmbu.teleport(*GOAL)
    nsmbu.wait_frames(60)
    # Soft-cloud PS compiles on first draw; give it a moment.
    nsmbu.wait_frames(90)
    want = (1280 * scale, 720 * scale)
    path = OUT / f"_tmp_{scale}x.png"
    written = nsmbu.screenshot(str(path), size=want, timeout=15)
    im = Image.open(written).convert("RGB")
    return im


def crop_rel(im: Image.Image, box):
    w, h = im.size
    return im.crop(
        (int(box[0] * w), int(box[1] * h), int(box[2] * w), int(box[3] * h))
    )


def save_pair(name: str, im: Image.Image):
    im.save(OUT / f"{name}.png")
    ImageEnhance.Contrast(im).enhance(2.5).save(OUT / f"{name}_contrast.png")


def side(a: Image.Image, b: Image.Image, name: str):
    if a.size != b.size:
        b = b.resize(a.size, Image.Resampling.LANCZOS)
    out = Image.new("RGB", (a.width * 2 + 8, a.height), (0, 0, 0))
    out.paste(a, (0, 0))
    out.paste(b, (a.width + 8, 0))
    draw = ImageDraw.Draw(out)
    draw.rectangle((0, 0, 48, 16), fill=(0, 0, 0))
    draw.rectangle((a.width + 8, 0, a.width + 56, 16), fill=(0, 0, 0))
    draw.text((2, 2), "720", fill=(255, 255, 0))
    draw.text((a.width + 10, 2), "1440", fill=(255, 255, 0))
    out.save(OUT / f"{name}.png")
    ImageEnhance.Contrast(out).enhance(2.5).save(OUT / f"{name}_contrast.png")


def annotate(full: Image.Image) -> Image.Image:
    im = full.copy()
    draw = ImageDraw.Draw(im)
    w, h = im.size
    br = (
        int(BR[0] * w),
        int(BR[1] * h),
        int(BR[2] * w),
        int(BR[3] * h),
    )
    bw, bh = br[2] - br[0], br[3] - br[1]
    sky = (
        br[0] + int(SKY[0] * bw),
        br[1] + int(SKY[1] * bh),
        br[0] + int(SKY[2] * bw),
        br[1] + int(SKY[3] * bh),
    )
    soft = (
        br[0] + int(SOFT[0] * bw),
        br[1] + int(SOFT[1] * bh),
        br[0] + int(SOFT[2] * bw),
        br[1] + int(SOFT[3] * bh),
    )
    for box, color, label in (
        (br, (255, 255, 0), "BR crop"),
        (sky, (0, 255, 255), "sky gap (horizontal strips?)"),
        (soft, (255, 0, 255), "soft cloud body (grid/ribs?)"),
    ):
        draw.rectangle(box, outline=color, width=3)
        draw.rectangle((box[0], box[1] - 18, box[0] + 8 * len(label), box[1]), fill=(0, 0, 0))
        draw.text((box[0] + 2, box[1] - 16), label, fill=color)
    return im


im2 = boot_shot(2)
im2.save(OUT / "full_1440.png")
br2 = crop_rel(im2, BR)
save_pair("br_1440", br2)
save_pair("sky_gap_1440", crop_rel(br2, SKY))
save_pair("soft_body_1440", crop_rel(br2, SOFT))
annotate(im2).save(OUT / "annotated_1440.png")

im1 = boot_shot(1)
im1.save(OUT / "full_720.png")
br1 = crop_rel(im1, BR)
save_pair("br_720", br1)
save_pair("sky_gap_720", crop_rel(br1, SKY))
save_pair("soft_body_720", crop_rel(br1, SOFT))
annotate(im1).save(OUT / "annotated_720.png")

side(br1, br2, "side_br")
side(crop_rel(br1, SKY), crop_rel(br2, SKY), "side_sky")
side(crop_rel(br1, SOFT), crop_rel(br2, SOFT), "side_soft")

readme = OUT / "README.txt"
readme.write_text(
    """#69 cloud lookbook — tell me what still looks broken

Files (left=720 native, right=1440 in side_*.png):
annotated_1440.png  yellow=BR crop, cyan=sky gap, magenta=soft cloud body
side_br.png         BR soft-cloud region
side_sky.png        sky gap where horizontal strips show
side_soft.png       soft cloud interior (ribs / grid?)
*_contrast.png      same crops with contrast 2.5x

What helps most when you reply:
1. Which file + region (sky gap vs soft body vs elsewhere)
2. Whether 720 side looks fine to you in that same crop
3. What "broken" means here: horizontal strips, diagonal ribs,
 checker/grid, sharp steps, something else
4. Optional: circle/mark a PNG and point me at it

Note: thick horizontal blue strips that appear on BOTH sides of
side_sky are likely sky-layer art. The >720p bug should be something
that is worse or only on the 1440 side.
"""
)
boot_scale(2)
print(f"wrote lookbook under {OUT}", flush=True)
print(readme.read_text(), flush=True)
print("done; left open at resScale=2", flush=True)