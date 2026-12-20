"""Measure startup window pixels for one saved size at two internal scales.

    nsmbu-agent py -s winsize probes/window/window_size_saved.py
"""
import os

import nsmbu


def log_text():
    path = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "logs", "nsmbu.log")
    with open(path, encoding="utf-8", errors="replace") as handle:
        return handle.read()


def pick(text, needle):
    found = ""
    for line in text.splitlines():
        if needle in line:
            found = line
    return found


def boot(scale):
    try:
        nsmbu.close()
    except nsmbu.GameError:
        pass
    nsmbu.boot_settings(
        resScale=str(scale),
        windowWidth="1280",
        windowHeight="720",
        drcMode="off",
        audioMute="1",
        tvFullScreen="0",
    )
    nsmbu.open()
    nsmbu.wait_frames(45)
    text = log_text()
    print("scale", scale, flush=True)
    print(pick(text, "internal resolution"), flush=True)
    print(pick(text, "TV pixels"), flush=True)
    print(pick(text, "TV swapchain"), flush=True)
    settings = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "settings.ini")
    print(open(settings, encoding="utf-8").read(), flush=True)
    nsmbu.close()
    return pick(text, "TV pixels")


def main():
    one = boot(1)
    three = boot(3)
    if one != three:
        raise SystemExit(f"window pixels changed with internal resolution: {one} vs {three}")
    print("ok", one, flush=True)


if __name__ == "__main__":
    main()
