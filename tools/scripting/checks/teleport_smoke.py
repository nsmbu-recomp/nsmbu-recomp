"""Snap Mario with nsmbu.teleport and check status().player.

    nsmbu-agent py -s teleport checks/teleport_smoke.py

A directed open can keep scene=Map while the course is already drawn.
"""
import nsmbu


def near(a, b, tol=8):
    return abs(a - b) <= tol


print(nsmbu.open("1-1"), flush=True)
start = nsmbu.wait_course(pack="1-1")
p = start.player
goal_x = float(p["x"]) + 200
goal_y = float(p["y"]) + 80
goal_z = float(p["z"])
nsmbu.teleport(goal_x, goal_y, goal_z)
after = nsmbu.status().player
print(f"start=({p['x']:.1f},{p['y']:.1f},{p['z']:.1f})", flush=True)
print(f"after=({after['x']:.1f},{after['y']:.1f},{after['z']:.1f})", flush=True)
if not near(after["x"], goal_x) or not near(after["y"], goal_y):
    raise SystemExit("teleport missed the goal")
shot = nsmbu.screenshot("/tmp/nsmbu-recomp/teleport-smoke.png")
print(f"shot={shot}", flush=True)
nsmbu.close()
print("ok", flush=True)
