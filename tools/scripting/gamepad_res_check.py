"""GamePad picture size follows Internal resolution.

    python tools/scripting/gamepad_res_check.py -s gpres

Boots GamePad only at 720p.
The GamePad scan must be 854x480 and the TV scan 1280x720.
Then Settings → Graphics → 1440p.
The GamePad scan must become 1708x960 and the TV scan 2560x1440.
The check fails when either scan stays at the old size.
"""

import os
import sys
import time

from PIL import Image

import nsmbu

sys.path.insert(0, os.path.join(nsmbu.ROOT, "tools", "lib"))
import tmpdir

session = nsmbu.session("gpres")
OUT = tmpdir.path("gamepad-res")
LOG = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", session.name, "logs", "nsmbu.log")
SETTINGS = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", session.name, "settings.ini")


def shot(name, drc):
    path = os.path.join(OUT, name)
    session.exchange({"cmd": "screenshot", "path": path, "drc": drc})
    size = Image.open(path).size
    print(f"shot {path} {size[0]}x{size[1]} drc={int(drc)}", flush=True)
    return size


def write_settings(res_scale):
    user = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", session.name)
    os.makedirs(user, exist_ok=True)
    src = os.path.join(nsmbu.ROOT, "nsmbu", "settings.ini")
    dst = os.path.join(user, "settings.ini")
    lines = []
    if os.path.isfile(src):
        with open(src, encoding="utf-8") as fh:
            lines = fh.readlines()
    keys = {
        "drcMode": "gamepad",
        "resScale": str(res_scale),
        "noclip": "0",
        "superStar": "0",
        "infiniteTime": "1",
        "audioMute": "1",
        "fxaa": "1",
    }
    seen = set()
    out = []
    for line in lines:
        key = line.split("=", 1)[0]
        if key in keys:
            out.append(f"{key}={keys[key]}\n")
            seen.add(key)
        else:
            out.append(line)
    for key, value in keys.items():
        if key not in seen:
            out.append(f"{key}={value}\n")
    with open(dst, "w", encoding="utf-8") as fh:
        fh.writelines(out)


def expect(label, got, want):
    if got != want:
        raise SystemExit(f"{label}: got {got[0]}x{got[1]}, want {want[0]}x{want[1]}")


def wait_boot(timeout=40):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        status = session.status()
        print(status, flush=True)
        if status.scene and status.scene not in ("Boot", "Flow", ""):
            return status
        time.sleep(0.5)
    raise SystemExit("timeout waiting for boot")


def wait_scans(timeout=20):
    deadline = time.monotonic() + timeout
    last = None
    while time.monotonic() < deadline:
        try:
            return shot("wait-tv.png", False), shot("wait-drc.png", True)
        except Exception as exc:
            last = exc
            time.sleep(0.4)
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
    if not os.path.isfile(LOG):
        return False
    with open(LOG, encoding="utf-8", errors="replace") as fh:
        return text in fh.read()


def click_1440p():
    session.overlay_open("graphics")
    deadline = time.monotonic() + 5
    while time.monotonic() < deadline:
        names = session.overlay().names()
        if "1440p" in names:
            break
        time.sleep(0.1)
    else:
        raise SystemExit(f"Graphics tab missing 1440p: {session.overlay().names()}")
    session.overlay_click("1440p")
    deadline = time.monotonic() + 5
    while time.monotonic() < deadline:
        if saved_scale() == "2" or log_has("[gfx] internal resolution 2x"):
            session.overlay_close()
            return
        time.sleep(0.2)
    session.overlay_close()
    raise SystemExit(f"1440p click did not apply, resScale={saved_scale()}")


def measure(tag, tv_want, drc_want, timeout=8):
    deadline = time.monotonic() + timeout
    last_tv = last_drc = None
    while time.monotonic() < deadline:
        last_drc = shot(f"{tag}-drc.png", True)
        last_tv = shot(f"{tag}-tv.png", False)
        if last_tv == tv_want and last_drc == drc_want:
            return
        time.sleep(0.4)
    expect(f"{tag} TV", last_tv, tv_want)
    expect(f"{tag} GamePad", last_drc, drc_want)


def boot(res_scale):
    write_settings(res_scale)
    os.environ["NSMBU_DRC_MODE"] = "gamepad"
    session.open()
    wait_boot()
    wait_scans()


def main():
    os.makedirs(OUT, exist_ok=True)
    boot(1)
    measure("01-1x", (1280, 720), (854, 480))
    click_1440p()
    measure("02-live-2x", (2560, 1440), (1708, 960))
    session.close()
    time.sleep(1.0)
    boot(2)
    measure("03-boot-2x", (2560, 1440), (1708, 960))
    print("GamePad and TV scans follow Internal resolution", flush=True)
    session.close()


if __name__ == "__main__":
    try:
        main()
    except Exception:
        try:
            session.close()
        except Exception:
            pass
        raise
