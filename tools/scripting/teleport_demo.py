"""Show session.teleport with before/after screenshots in 1-1.

    python tools/scripting/teleport_demo.py -s teleport
"""
import os
import time

import nsmbu

session = nsmbu.session("teleport")
SHOT_DIR = "/tmp/nsmbu-recomp"


def quiet_cheats():
    path = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", session.name, "settings.ini")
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


def full_status():
    return session.exchange({"cmd": "status"})


def course_up(status, full):
    return status.pack == "1-1" and bool(full.get("area")) and bool(full.get("course"))


def player_xy(status):
    player = status.player
    if not player:
        return None
    x = float(player.get("x", 0))
    y = float(player.get("y", 0))
    if abs(x) <= 50 or y >= -200:
        return None
    return x, y


def wait_ready(timeout=180):
    deadline = time.monotonic() + timeout
    last_print = 0.0
    while True:
        status = session.status()
        full = full_status()
        session.pulse(status)
        pos = player_xy(status)
        now = time.monotonic()
        if now - last_print >= 2.0:
            print(f"{status} area={full.get('area')} course={full.get('course')}", flush=True)
            last_print = now
        if course_up(status, full) and pos is not None:
            return status
        if now >= deadline:
            raise SystemExit(f"timeout waiting for 1-1: {status}")
        time.sleep(0.25)


def set_checked(name, on, timeout=8):
    deadline = time.monotonic() + timeout
    while True:
        session.overlay_open("cheats")
        item = session.overlay().find(name)
        checked = item is not None and item.get("checked") == 1
        if item is not None and checked == on:
            print(f"{name}={int(on)}", flush=True)
            return
        if item is not None:
            session.overlay_click(name)
        if time.monotonic() >= deadline:
            raise SystemExit(f"timeout setting {name}={int(on)}")
        time.sleep(0.15)


def settle(frames=45):
    before = float(session.status().step)
    deadline = time.monotonic() + max(4.0, frames / 20.0)
    while time.monotonic() < deadline:
        if float(session.status().step) >= before + frames:
            return
        time.sleep(0.05)


quiet_cheats()
print(session.open("1-1"), flush=True)
start = wait_ready()
print(f"ready {start}", flush=True)
set_checked("Enable cheats", True)
set_checked("Noclip", True)
session.overlay_close()
settle(30)

p = session.status().player
before_path = os.path.join(SHOT_DIR, "teleport-before.png")
session.screenshot(before_path)
print(f"before=({p['x']:.1f},{p['y']:.1f},{p['z']:.1f}) shot={before_path}", flush=True)

goal_x = float(p["x"]) + 1200
goal_y = float(p["y"]) + 400
session.teleport(goal_x, goal_y)
settle(60)
after = session.status().player
after_path = os.path.join(SHOT_DIR, "teleport-after.png")
session.screenshot(after_path)
print(f"after=({after['x']:.1f},{after['y']:.1f},{after['z']:.1f}) shot={after_path}", flush=True)

dx = after["x"] - p["x"]
dy = after["y"] - p["y"]
print(f"delta=({dx:.1f},{dy:.1f})", flush=True)
if abs(after["x"] - goal_x) > 16 or abs(after["y"] - goal_y) > 16:
    raise SystemExit("teleport missed the goal")
session.close()
print("ok", flush=True)
