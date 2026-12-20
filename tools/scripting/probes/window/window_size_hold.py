"""Open the TV window and leave it up for a desktop capture.

    nsmbu-agent py -s winsize probes/window/window_size_hold.py
"""
import nsmbu

nsmbu.boot_settings(
    resScale="1",
    windowWidth="1280",
    windowHeight="720",
    drcMode="off",
    audioMute="1",
    tvFullScreen="0",
)
nsmbu.open()
nsmbu.wait_frames(90)
print(nsmbu.status(), flush=True)
print(nsmbu.log(tag="display", lines=8), flush=True)
