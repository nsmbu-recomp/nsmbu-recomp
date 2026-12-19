"""Open Settings on the title and save one picture of the glass panel.

    nsmbu-agent py -s glass checks/settings_glass.py
"""

import os

import nsmbu

os.environ["NSMBU_TEST_OVERLAY"] = "open"
nsmbu.open()

try:
    last = nsmbu.wait(lambda status: status.scene == "Title", timeout=180)
except nsmbu.GameError as error:
    raise SystemExit(f"timeout waiting for scene Title: {error}")

print(last)
print(nsmbu.ui())
print(nsmbu.screenshot("/tmp/nsmbu-recomp/settings-glass.png"))
