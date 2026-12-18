"""Boot the fixed soft-cloud build at 4K and park at the #69 cloud vantage.

Leaves the game open for a human to look at the soft-cloud sky. The fix is
the default rewrite mode (bias = log2(resScale)); this script only picks the
verified viewing setup: resScale=3 (2160p) in 1-1, camera at the GOAL pose
where the hatch used to be obvious. Noclip and infinite time stay on so the
view can be flown around.

    timeout 300 python tools/scripting/cloud69_show.py -s cloud69
"""

import hashlib
import os
import sys
import time
from pathlib import Path

from PIL import Image

import nsmbu

session = nsmbu.session("cloud69")
SETTINGS = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / session.name / "settings.ini"
LOG = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / session.name / "logs" / "nsmbu.log"
GOAL = (472.0, -608.0, 3000.0)
PACK = "1-1"
SCALE = 3


def write_settings(scale: int):
    lines = {
        "cheatsEnabled": "1",
        "infiniteTime": "1",
        "noclip": "1",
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
    raise SystemExit("teleport did not land on the GOAL pose")


def wait_fix_log(timeout=30):
    """The soft-cloud PS logs its rewrite on first draw; the fix must be live.

    With NSMBU_CLOUD69_SHOW set the stage probe replaces the fix rewrite, so
    any cloud-lod line from this boot confirms the shader drew."""
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        text = LOG.read_text(errors="replace") if LOG.is_file() else ""
        for line in text.splitlines():
            if "cloud-lod" in line and f"res={SCALE}" in line:
                print(f"log: {line}", flush=True)
                return
        time.sleep(0.5)
    raise SystemExit(f"no cloud-lod line after teleport")


def wait_frame(target, timeout=150):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        status = session.status()
        if int(getattr(status, "frame", 0) or 0) >= target:
            print(f"frame {status.frame} — capturing", flush=True)
            return
        time.sleep(1.0)
    raise SystemExit(f"frame {target} not reached")


def stable_shot(tag: str):
    """Screenshot that waits until the game's async capture settles."""
    want = (1280 * SCALE, 720 * SCALE)
    out = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / "cloud69"
    out.mkdir(parents=True, exist_ok=True)
    # The capture is async and the path may hold a previous run's picture:
    # two identical reads of a stale file look "stable". Clear it first.
    raw = out / f"raw_{tag}.png"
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
            if prev is not None and data == prev:
                im = cand
                break
            prev = data
        except Exception:
            pass
        time.sleep(0.25)
    if im is None:
        raise SystemExit(f"unstable screenshot {raw}")
    final = out / f"{tag}.png"
    im.save(final)
    print(f"{final} size={im.size} md5={hashlib.md5(im.tobytes()).hexdigest()[:12]}", flush=True)


def main(argv):
    if argv:
        raise SystemExit("usage: python tools/scripting/cloud69_show.py -s NAME")
    write_settings(SCALE)
    try:
        session.close()
    except nsmbu.GameError:
        pass
    time.sleep(0.4)
    # Fresh log so the rewrite line can only come from this boot.
    LOG.unlink(missing_ok=True)
    print(session.open(PACK, area=2, entrance=0), flush=True)
    session.watch(quiet=None)
    wait_ready()
    session.settings(cheatsEnabled=True, noclip=True, infiniteTime=True, superStar=False)
    session.teleport(*GOAL)
    wait_pose()
    wait_fix_log()
    if frame_target := os.environ.get("NSMBU_CLOUD69_FRAME"):
        wait_frame(int(frame_target))
    if shot := os.environ.get("NSMBU_CLOUD69_SHOT"):
        stable_shot(shot)
    status = session.status()
    print(f"{status}", flush=True)
    print(
        f"left open at resScale={SCALE} ({1280 * SCALE}x{720 * SCALE}) on the "
        f"cloud vantage; close with close.py -s {session.name}",
        flush=True,
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
