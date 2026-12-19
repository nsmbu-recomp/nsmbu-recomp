"""Connect player 2, send a pad press, teleport player 1, and disconnect.

    nsmbu-agent py -s p2pad checks/player_connect.py

A directed open can keep scene=Map while the course is already drawn.
Wait for drawn frames before the TV screenshot. The first frame after
wait_course can still be a fade.
"""
from PIL import Image

import nsmbu


def row_for(rows, player):
    for row in rows:
        if int(row.get("player", 0)) == player:
            return row
    return None


print(nsmbu.open("1-1"), flush=True)
nsmbu.wait_course(pack="1-1")
nsmbu.wait_frames(90)
print(nsmbu.status(), flush=True)
nsmbu.player_connect(2)
rows = nsmbu.players()
print("players", rows, flush=True)
got = row_for(rows, 2)
if not got or not got.get("connected") or not got.get("scripting"):
    raise SystemExit("player 2 did not connect")
nsmbu.press("A", frames=8, player=2)
nsmbu.stick(1, 0, frames=8, player=2)
start = nsmbu.status().player
nsmbu.teleport(float(start["x"]) + 40, float(start["y"]), float(start["z"]))
after = nsmbu.status().player
if abs(float(after["x"]) - (float(start["x"]) + 40)) > 8:
    raise SystemExit("teleport missed the goal")
nsmbu.wait_frames(30)
print(nsmbu.status(), flush=True)
shot = nsmbu.screenshot("/tmp/nsmbu-recomp/player-connect.png")
print(f"shot={shot}", flush=True)
im = Image.open(shot).convert("RGB")
extrema = im.getextrema()
span = max(hi - lo for lo, hi in extrema)
if span < 80:
    raise SystemExit("screenshot is still a fade")
nsmbu.player_disconnect(2)
rows = nsmbu.players()
got = row_for(rows, 2)
if got and got.get("scripting"):
    raise SystemExit("player 2 stayed connected")
nsmbu.close()
print("ok", flush=True)
