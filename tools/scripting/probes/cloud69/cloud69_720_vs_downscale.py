"""Native 720p vs 1440p→720 downscale compare for #69 soft-cloud BR crop.

Boots resScale=1, screenshots; boots resScale=2, screenshots; Lanczos-
downscales the 1440p frame to 1280x720; writes side-by-side and diff of
the BR soft-cloud region under .tmp/game-verify/cloud69/.

    timeout 420 nsmbu-agent py -s cloud69 probes/cloud69/cloud69_720_vs_downscale.py
"""

import hashlib

import numpy as np
from PIL import Image, ImageChops, ImageEnhance, ImageOps

import nsmbu

from _cloud69 import BR, GOAL, PACK, boot_scale, open_course_scale, out_dir

OUT = out_dir()


def boot_and_shot(scale: int) -> Image.Image:
    open_course_scale(scale)
    nsmbu.fly_cheats()
    nsmbu.wait_frames(12)
    nsmbu.teleport(*GOAL)
    nsmbu.wait_frames(48)
    nsmbu.fail_when(nsmbu.left_pack(PACK), f"left {PACK}")
    want = (1280 * scale, 720 * scale)
    path = OUT / f"cmp_{scale}x_full.png"
    written = nsmbu.screenshot(str(path), size=want, timeout=15)
    im = Image.open(written).convert("RGB")
    print(f"scale={scale} full={im.size}", flush=True)
    return im


def br_crop(im: Image.Image) -> Image.Image:
    w, h = im.size
    box = (
        int(BR[0] * w),
        int(BR[1] * h),
        int(BR[2] * w),
        int(BR[3] * h),
    )
    return im.crop(box)


def row_blue_stats(crop: Image.Image):
    a = np.asarray(crop).astype(float)
    left = a[:, : a.shape[1] // 2]
    b = left[:, :, 2].mean(1)
    return float(b.std()), float(np.abs(np.diff(b)).max())


OUT.mkdir(parents=True, exist_ok=True)

native720 = boot_and_shot(1)
hi1440 = boot_and_shot(2)

down720 = hi1440.resize((1280, 720), Image.Resampling.LANCZOS)

native720.save(OUT / "cmp_native_720.png")
down720.save(OUT / "cmp_down_720.png")
hi1440.save(OUT / "cmp_native_1440.png")

br_n = br_crop(native720)
br_d = br_crop(down720)
if br_n.size != br_d.size:
    br_d = br_d.resize(br_n.size, Image.Resampling.LANCZOS)

br_n.save(OUT / "cmp_br_native_720.png")
br_d.save(OUT / "cmp_br_down_720.png")
ImageEnhance.Contrast(br_n).enhance(2.5).save(OUT / "cmp_br_native_720_contrast.png")
ImageEnhance.Contrast(br_d).enhance(2.5).save(OUT / "cmp_br_down_720_contrast.png")

side = Image.new("RGB", (br_n.width * 2 + 8, br_n.height))
side.paste(br_n, (0, 0))
side.paste(br_d, (br_n.width + 8, 0))
side.save(OUT / "cmp_br_side.png")
ImageEnhance.Contrast(side).enhance(2.5).save(OUT / "cmp_br_side_contrast.png")

diff = ImageChops.difference(br_n, br_d)
diff_boost = ImageOps.autocontrast(diff, cutoff=1)
diff.save(OUT / "cmp_br_diff.png")
diff_boost.save(OUT / "cmp_br_diff_boost.png")

a_n = np.asarray(br_n).astype(float)
a_d = np.asarray(br_d).astype(float)
mae = float(np.abs(a_n - a_d).mean())
rmse = float(np.sqrt(((a_n - a_d) ** 2).mean()))
n_std, n_jump = row_blue_stats(br_n)
d_std, d_jump = row_blue_stats(br_d)

print(
    f"native720 md5={hashlib.md5(br_n.tobytes()).hexdigest()[:12]} "
    f"Bstd={n_std:.2f} maxjump={n_jump:.2f}",
    flush=True,
)
print(
    f"down720   md5={hashlib.md5(br_d.tobytes()).hexdigest()[:12]} "
    f"Bstd={d_std:.2f} maxjump={d_jump:.2f}",
    flush=True,
)
print(f"br MAE={mae:.3f} RMSE={rmse:.3f} size={br_n.size}", flush=True)
print(
    f"wrote {OUT}/cmp_br_side.png cmp_br_diff_boost.png "
    f"cmp_br_native_720.png cmp_br_down_720.png",
    flush=True,
)
boot_scale(2)
print("done; left open at resScale=2", flush=True)