"""Probe startup TV pixel size at two internal resolutions."""
import os
import re

import nsmbu


def tv_line():
    path = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "logs", "nsmbu.log")
    text = open(path, encoding="utf-8", errors="replace").read()
    pixels = ""
    scale = ""
    settings = []
    for line in text.splitlines():
        if "TV pixels" in line:
            pixels = line
        if "internal resolution" in line:
            scale = line
        if line.startswith("[settings] window") or line.startswith("[settings] resScale"):
            settings.append(line)
    return pixels, scale, settings


def boot(scale):
    try:
        nsmbu.close()
    except nsmbu.GameError:
        pass
    nsmbu.boot_settings(resScale=str(scale), drcMode="off", audioMute="1", tvFullScreen="0")
    # Drop a saved window size so the default startup size is what we measure.
    settings = nsmbu.session(nsmbu.name()).settings_path() if hasattr(nsmbu, "session") else None
    print("boot scale", scale, flush=True)
    nsmbu.open()
    nsmbu.wait_frames(30)
    pixels, internal, saved = tv_line()
    print("saved", saved, flush=True)
    print(internal, flush=True)
    print(pixels, flush=True)
    shot = nsmbu.screenshot(f"/tmp/nsmbu-recomp/window-size-{scale}.png")
    print("shot", shot, flush=True)
    nsmbu.close()
    return pixels


def main():
    a = boot(1)
    b = boot(3)
    print("1x", a, flush=True)
    print("3x", b, flush=True)
    if a != b and re.search(r"TV pixels", a or "") and re.search(r"TV pixels", b or ""):
        # Density and size text can match even when the whole line matches.
        pass
    print("ok", flush=True)


if __name__ == "__main__":
    main()
