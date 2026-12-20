"""Capture the desktop soon after boot and again after the window settles.

    nsmbu-agent py -s winsize probes/window/window_size_shots.py
"""
import os
import subprocess

import nsmbu


OUT = "/tmp/nsmbu-recomp/window-desk"


def desktop(path):
    os.makedirs(OUT, exist_ok=True)
    subprocess.check_call(
        [
            "gdbus",
            "call",
            "--session",
            "--dest",
            "org.cinnamon.Screenshot",
            "--object-path",
            "/org/cinnamon/Screenshot",
            "--method",
            "org.cinnamon.Screenshot.Screenshot",
            "false",
            path,
            "false",
        ]
    )
    print("desktop", path, flush=True)


def events():
    path = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "logs", "nsmbu.log")
    with open(path, encoding="utf-8", errors="replace") as handle:
        for line in handle:
            if "[display] TV" in line or "TV swapchain" in line:
                print(line.rstrip(), flush=True)


def main():
    try:
        nsmbu.close()
    except nsmbu.GameError:
        pass
    nsmbu.boot_settings(
        resScale="1",
        windowWidth="1280",
        windowHeight="720",
        drcMode="off",
        audioMute="1",
        tvFullScreen="0",
    )
    nsmbu.open()
    nsmbu.wait_frames(8)
    desktop(os.path.join(OUT, "early.png"))
    events()
    nsmbu.wait_frames(180)
    desktop(os.path.join(OUT, "late.png"))
    events()
    print(nsmbu.status(), flush=True)
    nsmbu.close()


if __name__ == "__main__":
    main()
