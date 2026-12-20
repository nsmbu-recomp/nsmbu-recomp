"""Boot once and print TV window move and resize events.

    nsmbu-agent py -s winsize probes/window/window_size_events.py
"""
import os

import nsmbu


def boot(width, height):
    try:
        nsmbu.close()
    except nsmbu.GameError:
        pass
    nsmbu.boot_settings(
        resScale="2",
        windowWidth=str(width),
        windowHeight=str(height),
        drcMode="off",
        audioMute="1",
        tvFullScreen="0",
    )
    nsmbu.open()
    nsmbu.wait_frames(180)
    path = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "logs", "nsmbu.log")
    print("case", width, height, flush=True)
    with open(path, encoding="utf-8", errors="replace") as handle:
        for line in handle:
            if "[display]" in line or "TV swapchain" in line or "refresh rate" in line:
                print(line.rstrip(), flush=True)
    print(nsmbu.status(), flush=True)
    nsmbu.close()


def main():
    boot(1280, 720)
    boot(1880, 1080)


if __name__ == "__main__":
    main()
