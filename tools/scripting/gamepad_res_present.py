"""Present the GamePad-only window at 720p and 1440p.

    python tools/scripting/gamepad_res_present.py -s gpres

Boots GamePad only at 720p and dumps the presented window.
Then boots at 1440p and dumps it again.
The GamePad scan must be 854x480 then 1708x960.
The check fails when the presented GamePad picture stays at the 720p scan.
"""

import os
import sys
import time

from PIL import Image, ImageFilter, ImageStat

import nsmbu

sys.path.insert(0, os.path.join(nsmbu.ROOT, "tools", "lib"))
import tmpdir

session = nsmbu.session("gpres")
OUT = tmpdir.path("gamepad-res")
CAPTURE_FRAME = 2400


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


def shot(name, drc):
    path = os.path.join(OUT, name)
    if os.path.isfile(path):
        os.remove(path)
    session.exchange({"cmd": "screenshot", "path": path, "drc": drc})
    im = Image.open(path)
    print(f"shot {path} {im.size[0]}x{im.size[1]} drc={int(drc)}", flush=True)
    return path, im.size


def edge_score(path):
    im = Image.open(path).convert("L")
    edges = im.filter(ImageFilter.FIND_EDGES)
    return ImageStat.Stat(edges).mean[0]


def wait_capture(path, timeout=50):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        status = session.status()
        print(status, flush=True)
        if os.path.isfile(path) and os.path.getsize(path) > 0:
            return status
        time.sleep(0.4)
    raise SystemExit(f"missing present capture {path}")


def open_game():
    deadline = time.monotonic() + 20
    last = None
    while time.monotonic() < deadline:
        try:
            session.open()
            return
        except OSError as exc:
            last = exc
            if getattr(exc, "errno", None) != 26:
                raise
            time.sleep(0.5)
    raise SystemExit(f"game binary stayed busy: {last}")


def wait_closed(timeout=15):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        try:
            session.status()
        except Exception:
            return
        time.sleep(0.2)
    raise SystemExit("game did not stop")


def boot_dump(tag, res_scale, present_path):
    if os.path.isfile(present_path):
        os.remove(present_path)
    write_settings(res_scale)
    os.environ["NSMBU_DRC_MODE"] = "gamepad"
    os.environ["NSMBU_PRESENT_CAPTURE_FRAME"] = str(CAPTURE_FRAME)
    os.environ["NSMBU_PRESENT_CAPTURE_PATH"] = present_path
    open_game()
    wait_capture(present_path)
    time.sleep(0.4)
    drc_path, drc_size = shot(f"{tag}-drc.png", True)
    tv_path, tv_size = shot(f"{tag}-tv.png", False)
    present = Image.open(present_path)
    print(
        f"present {present_path} {present.size[0]}x{present.size[1]} edge={edge_score(present_path):.2f}",
        flush=True,
    )
    session.close()
    wait_closed()
    time.sleep(1.0)
    return drc_size, tv_size, present.size, edge_score(present_path)


def main():
    os.makedirs(OUT, exist_ok=True)
    drc1, tv1, present1, edge1 = boot_dump("present-1x", 1, os.path.join(OUT, "present-1x.png"))
    drc2, tv2, present2, edge2 = boot_dump("present-2x", 2, os.path.join(OUT, "present-2x.png"))
    if drc1 != (854, 480) or tv1 != (1280, 720):
        raise SystemExit(f"720p scans TV {tv1} GamePad {drc1}")
    if drc2 != (1708, 960) or tv2 != (2560, 1440):
        raise SystemExit(f"1440p scans TV {tv2} GamePad {drc2}")
    if present1 != present2:
        raise SystemExit(f"present size changed {present1} -> {present2}")
    if edge2 <= edge1:
        raise SystemExit(f"1440p GamePad present stayed as soft as 720p ({edge1:.2f} -> {edge2:.2f})")
    print("GamePad scan and present dumps follow Internal resolution", flush=True)


if __name__ == "__main__":
    try:
        main()
    except Exception:
        try:
            session.close()
        except Exception:
            pass
        raise
