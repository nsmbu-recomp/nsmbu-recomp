"""Change Internal resolution on a live window and see whether the window size moves.

    nsmbu-agent py -s winsize probes/window/window_size_live_scale.py
"""
import os

import nsmbu


def log_path():
    return os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "logs", "nsmbu.log")


def swapchains():
    lines = []
    with open(log_path(), encoding="utf-8", errors="replace") as handle:
        for line in handle:
            if "TV swapchain" in line or "TV pixels" in line or "internal resolution" in line:
                lines.append(line.rstrip())
    return lines


def main():
    nsmbu.boot_settings(
        resScale="1",
        windowWidth="1280",
        windowHeight="720",
        drcMode="off",
        audioMute="1",
        tvFullScreen="0",
    )
    nsmbu.open()
    nsmbu.wait_frames(60)
    print("before", flush=True)
    for line in swapchains():
        print(line, flush=True)
    nsmbu.overlay_open("graphics")
    nsmbu.wait_frames(20)
    print(nsmbu.overlay().names(), flush=True)
    nsmbu.overlay_click("2160p/4K")
    nsmbu.wait_frames(90)
    print("after", flush=True)
    for line in swapchains():
        print(line, flush=True)
    settings = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "settings.ini")
    print(open(settings, encoding="utf-8").read(), flush=True)
    shot = nsmbu.screenshot("/tmp/nsmbu-recomp/window-desk/live-4k.png")
    print("shot", shot, flush=True)
    nsmbu.close()


if __name__ == "__main__":
    main()
