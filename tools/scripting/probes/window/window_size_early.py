"""Capture the desktop as soon as the TV window size is logged.

    nsmbu-agent py -s winsize probes/window/window_size_early.py
"""
import os
import subprocess
import threading
import time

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


def log_path():
    return os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "logs", "nsmbu.log")


def wait_log(needle, timeout=40):
    deadline = time.monotonic() + timeout
    path = log_path()
    while time.monotonic() < deadline:
        if os.path.isfile(path):
            with open(path, encoding="utf-8", errors="replace") as handle:
                text = handle.read()
            if needle in text:
                return text
        time.sleep(0.05)
    raise SystemExit(f"log missed {needle}")


def dump(text):
    for line in text.splitlines():
        if "[display] TV" in line or "TV swapchain" in line or "internal resolution" in line:
            print(line, flush=True)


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
    error = []

    def boot():
        try:
            nsmbu.open()
        except Exception as exc:
            error.append(exc)

    thread = threading.Thread(target=boot)
    thread.start()
    text = wait_log("TV pixels")
    desktop(os.path.join(OUT, "first-pixels.png"))
    dump(text)
    thread.join(timeout=90)
    if error:
        raise error[0]
    if thread.is_alive():
        raise SystemExit("open did not finish")
    time.sleep(0.2)
    desktop(os.path.join(OUT, "opened.png"))
    nsmbu.wait_frames(30)
    desktop(os.path.join(OUT, "frame30.png"))
    with open(log_path(), encoding="utf-8", errors="replace") as handle:
        dump(handle.read())
    nsmbu.wait_frames(150)
    desktop(os.path.join(OUT, "settled.png"))
    with open(log_path(), encoding="utf-8", errors="replace") as handle:
        dump(handle.read())
    print(nsmbu.status(), flush=True)
    nsmbu.close()


if __name__ == "__main__":
    main()
