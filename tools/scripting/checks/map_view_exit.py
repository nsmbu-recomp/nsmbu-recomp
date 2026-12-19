"""Open Map View on the world map, then press L again.

The zoomed view shows Hide Posts. After the second L the wide map is back
and that prompt is gone. A third L opens the zoom again.

    nsmbu-agent py -s mapview checks/map_view_exit.py
"""
import os

import nsmbu
import tmpdir

OUT = tmpdir.path("map-view-exit")
os.makedirs(OUT, exist_ok=True)


def shot(name):
    path = os.path.join(OUT, name)
    nsmbu.screenshot(path)
    print(f"shot {name} {nsmbu.status()}", flush=True)
    return path


print(nsmbu.reach_map(), flush=True)
shot("01-map.png")
nsmbu.press("L", frames=25)
nsmbu.wait_frames(90)
shot("02-zoom.png")
nsmbu.wait_frames(24)
nsmbu.press("L", frames=25)
nsmbu.wait_frames(90)
shot("03-after-l.png")
nsmbu.wait_frames(24)
nsmbu.press("L", frames=25)
nsmbu.wait_frames(90)
shot("04-reopen.png")
text = nsmbu.log(tag="mapview", lines=30)
print(text, flush=True)
with open(os.path.join(OUT, "mapview.log"), "w", encoding="utf-8") as handle:
    handle.write(text + "\n")
nsmbu.close()
print("closed", flush=True)
