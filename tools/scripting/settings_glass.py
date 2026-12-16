"""Open Settings on the title and save one picture of the glass panel.

    python tools/scripting/settings_glass.py -s glass
"""

import os

import nsmbu

os.environ["NSMBU_TEST_OVERLAY"] = "open"
session = nsmbu.session("glass")
session.open()

try:
    last = session.wait(lambda status: status.scene == "Title", timeout=180)
except nsmbu.GameError as error:
    raise SystemExit(f"timeout waiting for scene Title: {error}")

print(last)
print(session.ui())
print(session.screenshot("/tmp/nsmbu-recomp/settings-glass.png"))
