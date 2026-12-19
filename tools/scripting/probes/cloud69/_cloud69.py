"""Shared #69 cloud-banding boot, wait, and 1440p capture."""

import time
from pathlib import Path

import nsmbu

PACK = "1-1"
AREA = 2
ENTRANCE = 0
GOAL = (472.0, -608.0, 3000.0)
SIZE = (2560, 1440)
TIGHT = (1664, 792, 2508, 1368)
BR = (0.55, 0.45, 0.95, 0.92)
SOFT = (0.45, 0.35, 0.90, 0.80)


def out_dir():
    path = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / nsmbu.name()
    path.mkdir(parents=True, exist_ok=True)
    return path


def look_dir():
    path = out_dir() / "look"
    path.mkdir(parents=True, exist_ok=True)
    return path


def boot_scale(scale: int = 2):
    nsmbu.boot_settings(
        cheatsEnabled=True,
        infiniteTime=True,
        noclip=False,
        superStar=False,
        resScale=scale,
        windowWidth=1280 * scale,
        windowHeight=720 * scale,
    )


def boot():
    boot_scale(2)


def open_course(scale: int = 2):
    boot_scale(scale)
    try:
        nsmbu.close()
    except nsmbu.GameError:
        pass
    print(nsmbu.open(PACK, area=AREA, entrance=ENTRANCE), flush=True)
    status = nsmbu.wait_course(pack=PACK)
    nsmbu.fail_when(nsmbu.left_pack(PACK), "left pack")
    print(f"ready {status}", flush=True)
    return status


def open_course_scale(scale: int):
    return open_course(scale)


def fly_to_goal(*, frames_after: int = 30):
    nsmbu.fly_cheats()
    nsmbu.teleport(*GOAL)
    nsmbu.wait_frames(frames_after)
    print("at", nsmbu.status(), flush=True)


def set_p_acorn():
    nsmbu.overlay_open("cheats")
    enable = nsmbu.overlay().find("Enable cheats")
    if enable is not None and enable.get("checked") != 1:
        nsmbu.overlay_click("Enable cheats")
        nsmbu.wait_frames(12)
    nsmbu.overlay_click("P-Acorn")
    nsmbu.wait_frames(18)
    nsmbu.overlay_close()


def shot(name, *, size=SIZE):
    path = out_dir() / name
    written = nsmbu.screenshot(str(path), size=size, timeout=15)
    print(f"shot={written}", flush=True)
    return written


def stamp(prefix):
    return f"{prefix}_{int(time.time())}.png"