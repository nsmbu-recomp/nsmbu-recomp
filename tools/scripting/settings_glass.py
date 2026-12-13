"""Open Settings on the title and save one picture of the glass panel.

    python tools/scripting/settings_glass.py -s glass
"""

import os
import time

import nsmbu

os.environ["NSMBU_TEST_OVERLAY"] = "open"
nsmbu.open()

deadline = time.monotonic() + 180
last = None
while True:
    last = nsmbu.status()
    if last.scene == "Title":
        break
    if time.monotonic() >= deadline:
        print(last)
        raise SystemExit("timeout waiting for scene Title")
    time.sleep(0.25)

print(last)
print(nsmbu.ui())
print(nsmbu.screenshot("/tmp/nsmbu-recomp/settings-glass.png"))
