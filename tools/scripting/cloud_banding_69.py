"""Open the #69 cloud-banding spot and leave the game running.

    python tools/scripting/cloud_banding_69.py -s cloud69

Pack 1-1 area 2 (course2.bin), entrance 0, then teleport to the
debug dump coords. Boots with Internal resolution 1440p (resScale=2)
written into the session settings.ini before launch — scripting
settings() only persists that key and does not apply it live.
Does not close the session.
"""

import sys
import time
from pathlib import Path

import nsmbu

session = nsmbu.session("cloud69")

PACK = "1-1"
AREA = 2
ENTRANCE = 0
# From nsmbu/debug.txt 2026-12-16T23:10:31Z (issue #69 repro).
GOAL = (472.0, -608.0, 3000.0)
# 1440p preset = 2x of the 720p TV target.
RES_SCALE = 2


def write_boot_settings(path: Path):
    """Session settings loaded at launch. Must include resScale before open."""
    path.parent.mkdir(parents=True, exist_ok=True)
    lines = {
        "cheatsEnabled": "1",
        "infiniteTime": "1",
        "noclip": "0",
        "superStar": "0",
        "resScale": str(RES_SCALE),
        "windowWidth": "2560",
        "windowHeight": "1440",
    }
    if path.is_file():
        for raw in path.read_text().splitlines():
            if "=" not in raw or raw.lstrip().startswith("#"):
                continue
            key, _, value = raw.partition("=")
            key = key.strip()
            if key in ("noclip", "superStar"):
                lines[key] = "0"
            elif key not in lines:
                lines[key] = value.strip()
    text = "# New Super Mario Bros. U settings (settings overlay, ` or F12)\n"
    for key, value in sorted(lines.items()):
        text += f"{key}={value}\n"
    path.write_text(text)
    print(f"boot settings {path}: resScale={RES_SCALE} (1440p)", flush=True)


def wait_ready(timeout=180):
    deadline = time.monotonic() + timeout
    last_print = 0.0
    while True:
        status = session.status()
        full = session.exchange({"cmd": "status"})
        session.pulse(status)
        now = time.monotonic()
        if now - last_print >= 2.0:
            print(
                f"{status} area={full.get('area')} course={full.get('course')} "
                f"course_file={full.get('course_file')}",
                flush=True,
            )
            last_print = now
        player = status.player or {}
        x = float(player.get("x", 0))
        y = float(player.get("y", 0))
        if (
            status.pack == PACK
            and full.get("area")
            and full.get("course")
            and abs(x) > 50
            and y < -200
        ):
            return status
        if now >= deadline:
            raise SystemExit(f"timeout waiting for {PACK} area {AREA}: {status}")
        time.sleep(0.25)


def set_p_acorn():
    session.overlay_open("cheats")
    enable = session.overlay().find("Enable cheats")
    if enable is not None and enable.get("checked") != 1:
        session.overlay_click("Enable cheats")
        time.sleep(0.2)
    session.overlay_click("P-Acorn")
    time.sleep(0.3)
    session.overlay_close()


def main(argv):
    if argv:
        raise SystemExit(
            "usage: python tools/scripting/cloud_banding_69.py -s NAME"
        )
    settings = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / session.name / "settings.ini"
    try:
        session.close()
    except nsmbu.GameError:
        pass
    write_boot_settings(settings)

    print(session.open(PACK, area=AREA, entrance=ENTRANCE), flush=True)
    start = wait_ready()
    print(f"ready {start}", flush=True)

    session.settings(cheatsEnabled=True, noclip=True, superStar=False)
    time.sleep(0.2)
    session.teleport(*GOAL)
    time.sleep(0.3)
    set_p_acorn()
    session.settings(noclip=False)

    after = session.status()
    full = session.exchange({"cmd": "status"})
    print(f"at spot {after}", flush=True)
    print(
        f"course_file={full.get('course_file')} entrance={full.get('entrance')} "
        f"area_no={full.get('area_no')}",
        flush=True,
    )
    out = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / session.name
    out.mkdir(parents=True, exist_ok=True)
    shot_path = out / "cloud69.png"
    # Res scale can latch a few frames after course mount; retry until 1440p.
    shot = None
    for attempt in range(20):
        shot = session.screenshot(str(shot_path))
        try:
            from PIL import Image

            w, h = Image.open(shot).size
        except Exception as error:
            raise SystemExit(f"could not read screenshot {shot}: {error}")
        print(f"shot={shot} size={w}x{h}", flush=True)
        if w == 2560 and h == 1440:
            break
        time.sleep(0.5)
    else:
        raise SystemExit(f"expected 2560x1440 screenshot, got {w}x{h}")
    print(
        "game left open on session cloud69 at 1440p; look at the sky clouds",
        flush=True,
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
