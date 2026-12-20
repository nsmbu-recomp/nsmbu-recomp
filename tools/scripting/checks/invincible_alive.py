"""Invincible keeps Mario in the course through a pit, without Super Star.

    nsmbu-agent py -s invincible checks/invincible_alive.py

Opens 1-1, turns on Enable cheats and Invincible, and leaves Super Star and
Noclip off. Teleports Mario below the floor, waits, and checks that the
course is still running.
"""

import nsmbu


def course_up(status):
    return status.pack == "1-1" and status.area and status.course


def player_xy(status):
    player = status.player
    if not player:
        return None
    x = float(player.get("x", 0))
    y = float(player.get("y", 0))
    if abs(x) <= 50 or y >= -200:
        return None
    return x, y


try:
    nsmbu.clear_boot_cheats()
    print(nsmbu.open("1-1"), flush=True)
    status = nsmbu.wait_course(pack="1-1")
    start = player_xy(status)
    if start is None:
        raise SystemExit(f"Mario not standing in course: {status}")
    start_y = start[1]
    print(f"course mario {status}", flush=True)
    nsmbu.settings(
        cheatsEnabled=True,
        invincibility=True,
        noclip=False,
        superStar=False,
        infiniteTime=True,
    )
    nsmbu.wait_frames(12)
    nsmbu.teleport(start[0], -1562.0, float(status.player.get("z", 3000)))
    nsmbu.wait_frames(90)
    status = nsmbu.status()
    low = player_xy(status)
    print(f"below floor {status} area={status.area}", flush=True)
    if not course_up(status) or low is None:
        raise SystemExit("left the course below the floor")
    if low[1] > start_y - 400:
        raise SystemExit(f"did not reach the pit zone: start={start_y:.1f} now={low[1]:.1f}")
    shot = nsmbu.screenshot("/tmp/nsmbu-recomp/invincible-pit.png")
    print("shot", shot, flush=True)

    nsmbu.overlay_open("cheats")
    overlay = nsmbu.wait_overlay("Super Star")
    star = overlay.find("Super Star")
    inv = overlay.find("Invincible")
    noclip = overlay.find("Noclip")
    nsmbu.overlay_close()
    if star is None or star.get("checked") == 1:
        raise SystemExit(f"Super Star is not off: {star}")
    if inv is None or inv.get("checked") != 1:
        raise SystemExit(f"Invincible is not on: {inv}")
    if noclip is not None and noclip.get("checked") == 1:
        raise SystemExit(f"Noclip should be off: {noclip}")
    print("pass", flush=True)
finally:
    try:
        nsmbu.close()
    except nsmbu.GameError:
        pass