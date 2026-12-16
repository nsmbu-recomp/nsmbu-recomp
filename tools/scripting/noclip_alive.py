"""Noclip keeps Mario in the course through a pit, without Super Star.

    python tools/scripting/noclip_alive.py -s noclip

Opens 1-1, turns on Enable cheats and Noclip, and leaves Super Star off.
A directed open can keep scene=Map while the course is already drawn, and
the status player can keep z=3000 after Mario is on the floor. The actor
list omits that player. The check uses his x and y from status().
The stick flies him down through the floor, then back up.
Passes when he is still in the live course and the stick still moves him.
"""

import os
import time

import nsmbu

session = nsmbu.session("noclip")


def quiet_cheats():
    """Start with Noclip off so the course can spawn Mario before we fly."""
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


def wait_course(timeout=180):
    deadline = time.monotonic() + timeout
    last_print = 0.0
    stable = 0.0
    while True:
        status = session.status()
        full = full_status()
        session.pulse(status)
        now = time.monotonic()
        if now - last_print >= 2.0:
            print(f"{status} area={full.get('area')} course={full.get('course')}", flush=True)
            last_print = now
        if course_up(status, full):
            if stable == 0.0:
                stable = now
            elif now - stable >= 2.0:
                return status
        else:
            stable = 0.0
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
    before = float(session.status().step)
    session.stick(x, y, frames=frames)
    deadline = time.monotonic() + max(8.0, frames / 30.0)
    target = before + frames
    while time.monotonic() < deadline:
        if float(session.status().step) >= target - 1:
            return
        time.sleep(0.05)


def wait_player(timeout=30):
    """Noclip stays off until Mario is standing in the course."""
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
            return status, pos[1]
        if now >= deadline:
            try:
                print("shot", session.screenshot(), flush=True)
            except nsmbu.GameError as error:
                print(f"shot: {error}", flush=True)
            raise SystemExit(f"Mario is not standing in the course: {status}")
        time.sleep(0.25)


def main():
    quiet_cheats()
    print(session.open("1-1"), flush=True)
    wait_course()
    status, start_y = wait_player()
    print(f"course mario {status}", flush=True)
    set_checked("Enable cheats", True)
    set_checked("Super Star", False)
    set_checked("Noclip", True)
    session.overlay_close()
    time.sleep(0.3)
    print(f"start mario y={start_y:.1f}", flush=True)
    hold(0, -1, 120)
    status = session.status()
    low = player_xy(status)
    full = full_status()
    print(f"low {status} area={full.get('area')}", flush=True)
    if not course_up(status, full) or low is None:
        raise SystemExit("left the course while flying down")
    if low[1] > start_y - 400:
        raise SystemExit(f"did not fly below the floor: start={start_y:.1f} low={low[1]:.1f}")
    shot_low = session.screenshot("/tmp/nsmbu-recomp/noclip-low.png")
    print("shot", shot_low, flush=True)

    hold(0, 1, 40)
    status = session.status()
    risen = player_xy(status)
    full = full_status()
    print(f"risen {status} area={full.get('area')}", flush=True)
    if not course_up(status, full) or risen is None:
        raise SystemExit("left the course while flying up")
    if risen[1] < low[1] + 100:
        raise SystemExit(f"stick up did not raise Mario: low={low[1]:.1f} risen={risen[1]:.1f}")
    shot_up = session.screenshot("/tmp/nsmbu-recomp/noclip-up.png")
    print("shot", shot_up, flush=True)

    deadline = time.monotonic() + 8
    star = None
    while True:
        session.overlay_open("cheats")
        star = session.overlay().find("Super Star")
        if star is not None:
            break
        if time.monotonic() >= deadline:
            break
        time.sleep(0.15)
    session.overlay_close()
    if star is None or star.get("checked") == 1:
        raise SystemExit(f"Super Star is not off: {star}")
    print("pass", flush=True)


if __name__ == "__main__":
    try:
        main()
    finally:
        try:
            session.close()
        except nsmbu.GameError:
            pass
