"""Open 8-43 area 3 (final fight) and leave the game running.

    nsmbu-agent py -s bowser77 probes/bowser/bowser_arena_hold.py

Uses entrance 11 (checkpoint / normal create) so Mario finishes
DemoStartWait and draws. Entrance 7 is FinalBoss create: retail
initialFinalBoss is empty, so directed open can leave Mario invisible
while Jr and Peach still show.
"""

from pathlib import Path

import nsmbu

PACK = "8-43"
AREA = 3
# Checkpoint entrance in course3 (type 1 → initialNormal). FinalBoss
# entrance 7 leaves the player in DemoCreate with no model.
ENTRANCE = 11

nsmbu.clear_boot_cheats()
try:
    nsmbu.close()
except nsmbu.GameError:
    pass
print(nsmbu.open(PACK, area=AREA, entrance=ENTRANCE), flush=True)
try:
    st = nsmbu.wait_course(pack=PACK, timeout=120)
except nsmbu.GameError as error:
    raise SystemExit(f"timeout waiting for arena: {error}") from error
nsmbu.wait_frames(45)
st = nsmbu.status()
print(f"arena up {st}", flush=True)
print(nsmbu.actors(limit=32, radius=0), flush=True)
out = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / nsmbu.name()
out.mkdir(parents=True, exist_ok=True)
print(nsmbu.screenshot(str(out / "hold.png")), flush=True)
raise SystemExit(0)