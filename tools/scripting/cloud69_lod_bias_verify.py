"""Verify the soft-cloud fix and the output dither for #69 above 720p.

Three boots at GOAL, one game per scale, each on a cold shadercache and a
fresh nsmbu.log:

1. resScale=3 with NSMBU_CLOUD69_DISABLE=1 — hatched baseline.
2. resScale=1 — the 720p console look (the rewrite is skipped at 1x).
3. resScale=3 with the default rewrite — must read `cloud-lod ... mode=bias`
   with bias=log2(3) in this boot's log, look like the 720p truth, and show
   far less dot-hatch energy in the soft cloud bodies than the baseline.

Hatch metric: high-pass std at dot scale inside eroded cloud-body pixels of
the cloud ROI. The output dither is checked on the captured swap image in
the stripe zone: the 8-bit plateaus must be broken up and the dither noise
must be present. FAILS (exit 1) when the fixed 3x shot keeps the hatch,
drifts from the 720p look, mushes the clouds, the rewrite log line is
missing, or the swap image shows undithered banding plateaus.

    timeout 720 python tools/scripting/cloud69_lod_bias_verify.py -s cloud69

Leaves the game open at resScale=3 on the fixed path for a TV check.
"""

import math
import os
import shutil
import sys
import time
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageEnhance, ImageFilter

import nsmbu

session = nsmbu.session("cloud69")
OUT = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / "cloud69"
SETTINGS = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / session.name / "settings.ini"
CACHE = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / session.name / "shadercache"
LOG = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / session.name / "logs" / "nsmbu.log"
GOAL = (472.0, -608.0, 3000.0)
PACK = "1-1"
# Guest frame to capture at. The boot save-select card freezes the scene until
# ~frame 1500; the game is frame-deterministic, so every boot shoots at the
# same frame and the A/B compares identical cloud layouts.
TARGET_FRAME = 2400
BR = (0.55, 0.45, 0.95, 0.92)
# Cloud zone at the GOAL camera (see docs/plans/issue-69-cloud-banding.md).
CLOUD_ROI = (0.28, 0.28, 0.75, 0.70)
BRIGHT_ROI_MIN = {3: 25000, 2: 12000, 1: 5000}


def write_settings(scale: int):
    lines = {
        "cheatsEnabled": "1",
        "infiniteTime": "1",
        "noclip": "0",
        "superStar": "0",
        "resScale": str(scale),
        "windowWidth": str(1280 * scale),
        "windowHeight": str(720 * scale),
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


def wait_ready(timeout=180):
    deadline = time.monotonic() + timeout
    last = 0.0
    while True:
        status = session.status()
        full = session.exchange({"cmd": "status"})
        session.pulse(status)
        now = time.monotonic()
        if now - last >= 2.0:
            print(f"{status} area={full.get('area')}", flush=True)
            last = now
        player = status.player or {}
        if (
            status.pack == PACK
            and full.get("area")
            and abs(float(player.get("x", 0))) > 50
            and float(player.get("y", 0)) < -200
        ):
            return
        if now >= deadline:
            raise SystemExit(f"timeout: {status}")
        time.sleep(0.25)


def wait_pose(timeout=20):
    """Teleport landed and the camera settled on the GOAL pose."""
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        status = session.status()
        player = status.player or {}
        x = float(player.get("x", 0))
        y = float(player.get("y", 0))
        z = float(player.get("z", 0))
        if abs(x - GOAL[0]) < 5 and abs(y - GOAL[1]) < 5 and abs(z - GOAL[2]) < 5:
            return
        time.sleep(0.25)
    raise SystemExit(f"teleport did not land: {status}")


def wait_frame(target, timeout=150):
    """Wait until the guest frame counter reaches target (deterministic capture)."""
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        status = session.status()
        if int(getattr(status, "frame", 0) or 0) >= target:
            print(f"frame {status.frame} — capturing", flush=True)
            return
        time.sleep(1.0)
    raise SystemExit(f"frame {target} not reached: {status}")


def wait_log(needle_parts, timeout=60):
    """This boot's fresh log contains a line with all needle parts."""
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        text = LOG.read_text() if LOG.is_file() else ""
        hits = [ln for ln in text.splitlines() if all(p in ln for p in needle_parts)]
        if hits:
            print(f"log {hits[-1]}", flush=True)
            return hits[-1]
        time.sleep(0.25)
    raise SystemExit(f"log line {needle_parts} missing in {LOG}")


def bright_roi(im: Image.Image, scale: int) -> int:
    w, h = im.size
    box = (
        int(CLOUD_ROI[0] * w),
        int(CLOUD_ROI[1] * h),
        int(CLOUD_ROI[2] * w),
        int(CLOUD_ROI[3] * h),
    )
    a = np.asarray(im.crop(box))
    return int(((a[:, :, 0] >= 220) & (a[:, :, 1] >= 220) & (a[:, :, 2] >= 220)).sum())


def stable_shot(tag: str, scale: int) -> Image.Image:
    """Screenshot that waits until the game's async capture settles."""
    want = (1280 * scale, 720 * scale)
    OUT.mkdir(parents=True, exist_ok=True)
    # The capture is async and the path may hold a previous run's picture:
    # two identical reads of a stale file look "stable". Clear it first.
    raw = OUT / f"raw_check_{tag}.png"
    raw.unlink(missing_ok=True)
    raw = session.screenshot(str(raw))
    im = None
    prev = None
    deadline = time.monotonic() + 30.0
    while time.monotonic() < deadline:
        try:
            cand = Image.open(raw).convert("RGB")
            cand.load()
            data = cand.tobytes()
            if cand.size != want:
                time.sleep(0.15)
                continue
            if (
                prev is not None
                and data == prev
                and bright_roi(cand, scale) >= BRIGHT_ROI_MIN.get(scale, 4000)
            ):
                im = cand
                break
            prev = data
        except Exception:
            pass
        time.sleep(0.25)
    if im is None:
        raise SystemExit(f"unstable or cloudless screenshot {raw}")
    im.save(OUT / f"check_{tag}.png")
    return im


def boot_shot(tag: str, scale: int, disable: bool, ready_parts) -> tuple:
    if disable:
        os.environ["NSMBU_CLOUD69_DISABLE"] = "1"
    else:
        os.environ.pop("NSMBU_CLOUD69_DISABLE", None)
    # A fail armed in a previous boot must not judge the next boot's Boot scene.
    session.clear_fails()
    write_settings(scale)
    try:
        session.close()
    except nsmbu.GameError:
        pass
    time.sleep(0.4)
    # Rewrite changes need a cold shadercache: the cache key is the guest
    # shader, so a stale entry would serve the unrewritten SPIR-V. The cache
    # journal can land while the old game shuts down; retry until it is gone.
    for attempt in range(6):
        shutil.rmtree(CACHE, ignore_errors=True)
        if not CACHE.exists():
            break
        time.sleep(0.5)
    if CACHE.exists():
        raise SystemExit(f"could not clear {CACHE} — stale cache invalidates the check")
    LOG.unlink(missing_ok=True)
    # Capture the actual swap image at the capture frame: that is where the
    # 8-bit output quantization (and the dither) lives (#69).
    os.environ["NSMBU_PRESENT_CAPTURE_PATH"] = str(OUT / f"present_{tag}.png")
    os.environ["NSMBU_PRESENT_CAPTURE_FRAME"] = str(TARGET_FRAME)
    print(f"boot {tag} resScale={scale} disable={int(disable)}", flush=True)
    print(session.open(PACK, area=2, entrance=0), flush=True)
    full = session.exchange({"cmd": "status"})
    pid = full.get("pid")
    if not pid:
        raise SystemExit(f"no pid in status after boot {tag}")
    if pid in SEEN_PIDS:
        raise SystemExit(f"boot {tag} reused pid {pid} — attached to an old game")
    SEEN_PIDS.add(pid)
    print(f"pid {pid}", flush=True)
    session.watch(quiet=None)
    wait_ready()
    session.settings(cheatsEnabled=True, noclip=True, infiniteTime=True, superStar=False)
    session.teleport(*GOAL)
    wait_pose()
    session.fail_when(nsmbu.left_pack(PACK), f"left {PACK}")
    # The soft-cloud shader compiles when the sky first draws — past the boot
    # card and the map-to-course transition.
    wait_log(ready_parts)
    # The guest save-select card holds a static frame until ~frame 1500. The
    # game is frame-deterministic across runs, so capture every boot at the
    # same guest frame: the A/B then compares identical cloud layouts.
    wait_frame(TARGET_FRAME)
    return stable_shot(tag, scale), pid


def erode(mask: np.ndarray, it: int) -> np.ndarray:
    m = mask
    for _ in range(it):
        p = np.pad(m, 1, constant_values=False)
        m = (
            p[:-2, 1:-1]
            & p[2:, 1:-1]
            & p[1:-1, :-2]
            & p[1:-1, 2:]
            & p[:-2, :-2]
            & p[:-2, 2:]
            & p[2:, :-2]
            & p[2:, 2:]
            & p[1:-1, 1:-1]
        )
    return m


def hatch_metric(im: Image.Image, scale: int):
    """High-pass std at dot scale inside eroded cloud-body pixels."""
    w, h = im.size
    box = (
        int(CLOUD_ROI[0] * w),
        int(CLOUD_ROI[1] * h),
        int(CLOUD_ROI[2] * w),
        int(CLOUD_ROI[3] * h),
    )
    g = im.crop(box).convert("L")
    a = np.asarray(g, dtype=float)
    fine = np.asarray(g.filter(ImageFilter.GaussianBlur(1.2 * scale)), dtype=float)
    wide = np.asarray(g.filter(ImageFilter.GaussianBlur(12 * scale)), dtype=float)
    hp = a - fine
    mask = erode(wide > 185, max(1, int(2.5 * scale)))
    if mask.sum() < 500:
        return float("nan"), 0
    # Screenshots carry the output dither (TPDF, 1/255); the high-pass keeps
    # most of that white noise, so take its variance off before comparing.
    var = max(float(hp[mask].var()) - 0.15, 0.0)
    return float(math.sqrt(var)), int(mask.sum())


def br_crop(im: Image.Image) -> Image.Image:
    w, h = im.size
    return im.crop((int(BR[0] * w), int(BR[1] * h), int(BR[2] * w), int(BR[3] * h)))


def banding_metric(im: Image.Image):
    """Output-quantization plateaus in the stripe zone of the swap image.

    Returns (p90 plateau length, fraction of adjacent pixels differing by
    >=2 levels). With the output dither the plateaus break up (low p90) and
    the noise shows (nonzero fraction); without it the stripe returns as
    long 1-level plateaus with no noise."""
    w, h = im.size
    box = (int(0.815 * w), int(0.652 * h), int(0.869 * w), int(0.749 * h))
    a = np.asarray(im.crop(box).convert("L"), dtype=np.int32)
    runs = []
    for x in range(0, a.shape[1], 2):
        col = a[:, x]
        prev, n = col[0], 1
        for v in col[1:]:
            if v == prev:
                n += 1
            else:
                runs.append(n)
                prev, n = int(v), 1
        runs.append(n)
    r = np.array(runs) if runs else np.array([0])
    d = np.abs(np.diff(a, axis=0))
    return float(np.percentile(r, 90)), float(np.mean(d >= 2))


def sky_edges(crop: Image.Image):
    a = np.asarray(crop).astype(float)
    h, w, _ = a.shape
    sky = a[int(0.15 * h) : int(0.5 * h), int(0.05 * w) : int(0.35 * w)]
    b = sky[:, :, 2].mean(1)
    db = np.abs(np.diff(b))
    edges = np.where(db > 3)[0]
    groups = []
    for e in edges:
        if not groups or e > groups[-1][-1] + 2:
            groups.append([int(e)])
        else:
            groups[-1].append(int(e))
    return len(groups)


def soft(im: Image.Image) -> Image.Image:
    br = br_crop(im)
    return br.crop(
        (
            int(0.45 * br.width),
            int(0.35 * br.height),
            int(0.90 * br.width),
            int(0.80 * br.height),
        )
    )


def side_by_side(left: Image.Image, right: Image.Image, labels, path: Path):
    r = right.resize(left.size, Image.Resampling.LANCZOS) if right.size != left.size else right
    side = Image.new("RGB", (left.width * 2 + 8, left.height), (0, 0, 0))
    side.paste(left, (0, 0))
    side.paste(r, (left.width + 8, 0))
    draw = ImageDraw.Draw(side)
    draw.text((2, 2), labels[0], fill=(255, 255, 0))
    draw.text((left.width + 10, 2), labels[1], fill=(255, 255, 0))
    ImageEnhance.Contrast(side).enhance(2.0).save(path)


SEEN_PIDS: set = set()


def main(argv):
    if argv:
        raise SystemExit(
            "usage: python tools/scripting/cloud69_lod_bias_verify.py -s NAME"
        )
    for key in list(os.environ):
        if key.startswith("NSMBU_CLOUD69_"):
            os.environ.pop(key)
    os.environ.pop("NSMBU_OUTPUT_DITHER", None)
    OUT.mkdir(parents=True, exist_ok=True)
    try:
        session.close()
    except nsmbu.GameError:
        pass
    time.sleep(0.5)

    im_base, _ = boot_shot("base3x", 3, disable=True, ready_parts=("soft-cloud draw target",))
    m_base, n_base = hatch_metric(im_base, 3)

    im_truth, _ = boot_shot("truth1x", 1, disable=True, ready_parts=("soft-cloud draw target",))
    m_truth, n_truth = hatch_metric(im_truth, 1)
    e_truth = sky_edges(br_crop(im_truth))

    im_fix, _ = boot_shot("fix3x", 3, disable=False, ready_parts=("cloud-lod", "res="))
    line = wait_log(("cloud-lod", "res="))
    m_fix, n_fix = hatch_metric(im_fix, 3)
    e_fix = sky_edges(br_crop(im_fix))

    print(
        f"hatch hp_std: base3x={m_base:.3f} (n={n_base}) "
        f"truth1x={m_truth:.3f} (n={n_truth}) fix3x={m_fix:.3f} (n={n_fix})",
        flush=True,
    )
    print(f"sky bands: truth1x={e_truth} fix3x={e_fix}", flush=True)

    side_by_side(
        soft(im_base), soft(im_fix), ("3x stock", "3x fixed"), OUT / "check_side_hatch.png"
    )
    side_by_side(
        soft(im_truth), soft(im_fix), ("720 truth", "3x fixed"), OUT / "check_side_truth.png"
    )
    for tag, im in (("base3x", im_base), ("truth1x", im_truth), ("fix3x", im_fix)):
        br = br_crop(im)
        br.save(OUT / f"check_br_{tag}.png")
        ImageEnhance.Contrast(br).enhance(2.5).save(OUT / f"check_br_{tag}_contrast.png")

    fails = []
    if math.isnan(m_base) or math.isnan(m_fix) or math.isnan(m_truth):
        fails.append("cloud-body mask too small for metric")
    else:
        # Frame-matched captures are deterministic: base reads ~1.85, fix
        # ~1.18, truth ~1.3 at TARGET_FRAME. The floor only guards a scene
        # without clouds; the A/B below is the real hatch gate.
        if m_base < 1.4:
            fails.append(f"baseline showed no hatch (base3x hp_std={m_base:.3f}) — scene wrong")
        if m_fix > m_base * 0.8:
            fails.append(f"hatch not removed: fix3x {m_fix:.3f} > 0.8 * base3x {m_base:.3f}")
        if m_fix > m_truth * 1.4:
            fails.append(f"fix3x {m_fix:.3f} drifts from 720p look {m_truth:.3f}")
        if m_fix < m_truth * 0.45:
            fails.append(f"fix3x {m_fix:.3f} is mushy vs 720p look {m_truth:.3f}")
    if "mode=bias" not in line:
        fails.append(f"rewrite is not mode=bias: {line}")
    want = math.log2(3)
    try:
        got = float(line.split("bias=")[1].split()[0])
        if abs(got - want) > 0.02:
            fails.append(f"bias={got:.3f} != log2(3)={want:.3f}")
    except (IndexError, ValueError):
        fails.append(f"no bias= in log line: {line}")

    present_path = OUT / "present_fix3x.png"
    if not present_path.is_file():
        fails.append(f"no swap-image capture {present_path}")
    else:
        plateaus, noise = banding_metric(Image.open(present_path).convert("RGB"))
        print(f"swap image banding: plateau_p90={plateaus:.0f} noise_frac={noise:.3f}", flush=True)
        if plateaus > 8:
            fails.append(
                f"output stripe plateaus are back (p90={plateaus:.0f}) — output dither not applied"
            )
        if noise < 0.008:
            fails.append(f"no dither noise on the swap image (frac={noise:.3f})")

    if fails:
        for f in fails:
            print(f"FAIL: {f}", flush=True)
        return 1
    print(
        f"PASS: hatch gone at 3x (hp_std {m_base:.3f} -> {m_fix:.3f}, 720p truth {m_truth:.3f}), "
        f"output dither active; wrote {OUT}/check_side_hatch.png",
        flush=True,
    )
    print("left open at resScale=3 on the fixed path", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
