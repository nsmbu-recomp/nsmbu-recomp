"""Noclip keeps Mario in the course through a pit, without Super Star.

    nsmbu-agent py -s noclip checks/noclip_alive.py

Opens 1-1, turns on Enable cheats and Noclip, and leaves Super Star off.
A directed open can keep scene=Map while the course is already drawn, and
the status player can keep z=3000 after Mario is on the floor. The actor
list omits that player. The check uses his x and y from status().
The stick flies him down through the floor, then back up.
Passes when he is still in the live course and the stick still moves him.
"""

import os

import nsmbu


def quiet_cheats():
    """Start with Noclip off so the course can spawn Mario before we fly."""
    path = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "settings.ini")
    if not os.path.isfile(path):
        return
    lines = []
    for line in open(path, encoding="utf-8"):
        key = line.split("=", 1)[0]
        if key in ("noclip", "superStar"):
            lines.append(f"{key}=0\n")
        else:
            lines.append(line)
    with open(path, "w", encoding="utf-8") as fh:
        fh.writelines(lines)


def course_up(status):
    return status.pack == "1-1" and status.area and status.course


def set_checked(name, on):
    nsmbu.overlay_open("cheats")
    nsmbu.wait_overlay(name)
    item = nsmbu.overlay().find(name)
    checked = item is not None and item.get("checked") == 1
    if item is not None and checked != on:
        nsmbu.overlay_click(name)
        nsmbu.wait_overlay(name, checked=1 if on else 0)
    print(f"{name}={int(on)}", flush=True)


def player_xy(status):
    """Course Mario. z can stay 3000 on a directed open after he is on the floor."""
    player = status.player
    if not player:
        return None
    x = float(player.get("x", 0))
    y = float(player.get("y", 0))
    if abs(x) <= 50 or y >= -200:
        return None
    return x, y


def hold(x, y, frames):
    nsmbu.stick(x, y, frames=frames)
    nsmbu.wait_frames(frames)


try:
    quiet_cheats()
    print(nsmbu.open("1-1"), flush=True)
    nsmbu.wait_course(pack="1-1")
    status = nsmbu.wait_player()
    start_y = float(status.player["y"])
    print(f"course mario {status}", flush=True)
    set_checked("Enable cheats", True)
    set_checked("Super Star", False)
    set_checked("Noclip", True)
    nsmbu.overlay_close()
    nsmbu.wait_frames(18)
    print(f"start mario y={start_y:.1f}", flush=True)
    hold(0, -1, 120)
    status = nsmbu.status()
    low = player_xy(status)
    print(f"low {status} area={status.area}", flush=True)
    if not course_up(status) or low is None:
        raise SystemExit("left the course while flying down")
    if low[1] > start_y - 400:
        raise SystemExit(f"did not fly below the floor: start={start_y:.1f} low={low[1]:.1f}")
    shot_low = nsmbu.screenshot("/tmp/nsmbu-recomp/noclip-low.png")
    print("shot", shot_low, flush=True)

    hold(0, 1, 40)
    status = nsmbu.status()
    risen = player_xy(status)
    print(f"risen {status} area={status.area}", flush=True)
    if not course_up(status) or risen is None:
        raise SystemExit("left the course while flying up")
    if risen[1] < low[1] + 100:
        raise SystemExit(f"stick up did not raise Mario: low={low[1]:.1f} risen={risen[1]:.1f}")
    shot_up = nsmbu.screenshot("/tmp/nsmbu-recomp/noclip-up.png")
    print("shot", shot_up, flush=True)

    nsmbu.overlay_open("cheats")
    overlay = nsmbu.wait_overlay("Super Star")
    star = overlay.find("Super Star")
    nsmbu.overlay_close()
    if star is None or star.get("checked") == 1:
        raise SystemExit(f"Super Star is not off: {star}")
    print("pass", flush=True)
finally:
    try:
        nsmbu.close()
    except nsmbu.GameError:
        pass
