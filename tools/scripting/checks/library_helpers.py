"""Exercise the shared nsmbu helpers on a live 1-1 boot.

    nsmbu-agent py -s libhelp checks/library_helpers.py

Clears boot cheats, opens 1-1, waits until Mario is standing, reads actor
rows, writes a TV screenshot, turns on fly cheats, then quits through the
pause menu and waits for the world map.
"""
import nsmbu

SHOT = "/tmp/nsmbu-recomp/library-helpers.png"

nsmbu.clear_boot_cheats()
print(nsmbu.open("1-1"), flush=True)
status = nsmbu.wait_course(pack="1-1")
print(status, flush=True)
if not nsmbu.standing_player(status):
    raise SystemExit("mario is not standing")
nsmbu.wait_frames(90)

rows = nsmbu.actor_rows(limit=32, radius=0)
print(f"actors={len(rows)}", flush=True)
if not rows:
    raise SystemExit("actor_rows returned no actors")
goomba = nsmbu.find_profile(467, limit=32, radius=0)
print(f"goomba={goomba}", flush=True)

shot = nsmbu.screenshot(SHOT)
print(f"shot={shot}", flush=True)
nsmbu.screenshot(SHOT)

nsmbu.fly_cheats()
nsmbu.wait_frames(18)
print(nsmbu.status(), flush=True)

back = nsmbu.menu_quit()
print(back, flush=True)
if not nsmbu.map_ready(back):
    raise SystemExit("menu_quit did not reach the map")
nsmbu.close()
print("ok", flush=True)
