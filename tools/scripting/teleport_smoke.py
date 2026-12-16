"""Snap Mario with session.teleport and check status().player.

    python tools/scripting/teleport_smoke.py -s teleport

A directed open can keep scene=Map while the course is already drawn.
"""
import time

import nsmbu

session = nsmbu.session("teleport")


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


def near(a, b, tol=8):
    return abs(a - b) <= tol


print(session.open("1-1"), flush=True)
start = wait_ready()
p = start.player
goal_x = float(p["x"]) + 200
goal_y = float(p["y"]) + 80
goal_z = float(p["z"])
session.teleport(goal_x, goal_y, goal_z)
after = session.status().player
print(f"start=({p['x']:.1f},{p['y']:.1f},{p['z']:.1f})", flush=True)
print(f"after=({after['x']:.1f},{after['y']:.1f},{after['z']:.1f})", flush=True)
if not near(after["x"], goal_x) or not near(after["y"], goal_y):
    raise SystemExit("teleport missed the goal")
shot = session.screenshot("/tmp/nsmbu-recomp/teleport-smoke.png")
print(f"shot={shot}", flush=True)
session.close()
print("ok", flush=True)
