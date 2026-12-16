"""Open 8-43 area 3 (final fight) and leave the game running.

    python tools/scripting/bowser_arena_hold.py -s bowser77

Uses entrance 11 (checkpoint / normal create) so Mario finishes
DemoStartWait and draws. Entrance 7 is FinalBoss create: retail
initialFinalBoss is empty, so directed open can leave Mario invisible
while Jr and Peach still show.
"""

import sys
import time
from pathlib import Path

import nsmbu

PACK = "8-43"
AREA = 3
# Checkpoint entrance in course3 (type 1 → initialNormal). FinalBoss
# entrance 7 leaves the player in DemoCreate with no model.
ENTRANCE = 11


def main(argv):
    if argv:
        raise SystemExit("usage: python tools/scripting/bowser_arena_hold.py -s NAME")
    if not nsmbu.cli_session():
        nsmbu.session("bowser77")
    settings = Path(nsmbu.ROOT) / "nsmbu" / "sessions" / nsmbu.session_name() / "settings.ini"
    if settings.is_file():
        text = settings.read_text()
        for key in ("noclip=1", "superStar=1"):
            text = text.replace(key, key[:-1] + "0")
        settings.write_text(text)
    try:
        nsmbu.close()
    except nsmbu.GameError:
        pass
    print(
        nsmbu.open(PACK, f"--area={AREA}", f"--entrance={ENTRANCE}"),
        flush=True,
    )
    deadline = time.monotonic() + 120
    while time.monotonic() < deadline:
        st = nsmbu.status()
        full = nsmbu.exchange({"cmd": "status"})
        print(st, flush=True)
        if st.pack == PACK and full.get("area") and full.get("course"):
            player = st.player or {}
            x = float(player.get("x", 0))
            y = float(player.get("y", 0))
            if abs(x) > 50 and y < -200:
                time.sleep(1.5)
                st = nsmbu.status()
                print(f"arena up {st}", flush=True)
                print(nsmbu.actors(limit=32, radius=0), flush=True)
                out = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / nsmbu.session_name()
                out.mkdir(parents=True, exist_ok=True)
                print(nsmbu.screenshot(str(out / "hold.png")), flush=True)
                return 0
        time.sleep(0.5)
    raise SystemExit("timeout waiting for arena")


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
