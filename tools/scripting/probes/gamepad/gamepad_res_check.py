"""GamePad picture size follows Internal resolution.

    nsmbu-agent py -s gpres probes/gamepad/gamepad_res_check.py

Boots GamePad only at 720p.
The GamePad scan must be 854x480 and the TV scan 1280x720.
Then Settings → Graphics → 1440p.
The GamePad scan must become 1708x960 and the TV scan 2560x1440.
The check fails when either scan stays at the old size.
"""

import os
import sys
import time

import nsmbu
import tmpdir

REPRO = os.path.join(nsmbu.ROOT, "tools", "scripting", "repro")
if REPRO not in sys.path:
    sys.path.insert(0, REPRO)

from _gamepad import open_game, session_log, shot

OUT = tmpdir.path("gamepad-res")
SETTINGS = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "settings.ini")


def scan_size(name, drc):
    _path, im = shot(OUT, name, drc, ahead=None)
    return im.size


def expect(label, got, want):
    if got != want:
        raise SystemExit(f"{label}: got {got[0]}x{got[1]}, want {want[0]}x{want[1]}")


def wait_boot(timeout=40):
    try:
        return nsmbu.wait(
            lambda status: status.scene and status.scene not in ("Boot", "Flow", ""),
            timeout=timeout,
        )
    except nsmbu.GameError as error:
        raise SystemExit(f"timeout waiting for boot: {error}") from error


def wait_scans(timeout=20):
    deadline = time.monotonic() + timeout
    last = None
    while time.monotonic() < deadline:
        try:
            return scan_size("wait-tv.png", False), scan_size("wait-drc.png", True)
        except Exception as exc:
            last = exc
            nsmbu.wait_frames(24)
    raise SystemExit(f"scans not ready: {last}")


def saved_scale():
    if not os.path.isfile(SETTINGS):
        return None
    with open(SETTINGS, encoding="utf-8") as fh:
        for line in fh:
            if line.startswith("resScale="):
                return line.split("=", 1)[1].strip()
    return None


def log_has(text):
    path = session_log()
    if not os.path.isfile(path):
        return False
    with open(path, encoding="utf-8", errors="replace") as fh:
        return text in fh.read()


def click_1440p():
    nsmbu.overlay_open("graphics")
    nsmbu.wait_overlay("1440p")
    nsmbu.overlay_click("1440p")
    try:
        nsmbu.wait(
            lambda _status: saved_scale() == "2"
            or log_has("[gfx] internal resolution 2x"),
            timeout=5,
            quiet=None,
        )
    except nsmbu.GameError:
        nsmbu.overlay_close()
        raise SystemExit(f"1440p click did not apply, resScale={saved_scale()}")
    nsmbu.overlay_close()


def measure(tag, tv_want, drc_want, timeout=8):
    deadline = time.monotonic() + timeout
    last_tv = last_drc = None
    while time.monotonic() < deadline:
        last_drc = scan_size(f"{tag}-drc.png", True)
        last_tv = scan_size(f"{tag}-tv.png", False)
        if last_tv == tv_want and last_drc == drc_want:
            return
        nsmbu.wait_frames(24)
    expect(f"{tag} TV", last_tv, tv_want)
    expect(f"{tag} GamePad", last_drc, drc_want)


def boot(res_scale):
    nsmbu.boot_settings(
        drcMode="gamepad",
        resScale=str(res_scale),
        noclip="0",
        superStar="0",
        infiniteTime="1",
        audioMute="1",
        fxaa="1",
    )
    os.environ["NSMBU_DRC_MODE"] = "gamepad"
    nsmbu.open()
    wait_boot()
    wait_scans()


os.makedirs(OUT, exist_ok=True)
boot(1)
measure("01-1x", (1280, 720), (854, 480))
click_1440p()
measure("02-live-2x", (2560, 1440), (1708, 960))
nsmbu.close()
boot(2)
measure("03-boot-2x", (2560, 1440), (1708, 960))
print("GamePad and TV scans follow Internal resolution", flush=True)
nsmbu.close()