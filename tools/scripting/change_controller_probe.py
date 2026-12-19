"""Probe course pause Change Controller confirm.

    python tools/scripting/change_controller_probe.py -s padrole
"""

import os
import sys
import time

import nsmbu

sys.path.insert(0, os.path.join(nsmbu.ROOT, "tools", "lib"))
import tmpdir

session = nsmbu.session("padrole")
OUT = tmpdir.path("gamepad-touch")
LOG = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", session.name, "logs", "nsmbu.log")


def full_status():
    return session.exchange({"cmd": "status"})


def course_up(status, full):
    player = status.player
    if not player:
        return False
    x = float(player.get("x", 0))
    y = float(player.get("y", 0))
    return (
        status.pack == "1-1"
        and bool(full.get("area"))
        and bool(full.get("course"))
        and abs(x) > 50
        and y < -200
    )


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


def drc_shot(name):
    path = os.path.join(OUT, name)
    session.exchange({"cmd": "screenshot", "path": path, "drc": True})
    print(f"shot {path}", flush=True)
    return path


def dump_change_log():
    if not os.path.isfile(LOG):
        print(f"missing log {LOG}", flush=True)
        return
    with open(LOG, encoding="utf-8", errors="replace") as fh:
        lines = [line.rstrip() for line in fh if "[pad] pause " in line or "[pad] kpad channel " in line
                 or "[pad] role " in line or "[pad] play-log choice" in line
                 or "[pad] flag clear" in line or "[pad] style " in line
                 or "[pad] parent " in line or "[pad] remote " in line or "[pad] sys " in line]
    print("change log:", flush=True)
    for line in lines[-80:]:
        print(line, flush=True)


def write_settings():
    user = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", session.name)
    os.makedirs(user, exist_ok=True)
    dst = os.path.join(user, "settings.ini")
    with open(dst, "w", encoding="utf-8") as fh:
        fh.write("drcMode=gamepad\nnoclip=0\nsuperStar=0\ninfiniteTime=1\naudioMute=1\n")


def main():
    os.makedirs(OUT, exist_ok=True)
    write_settings()
    os.environ["NSMBU_DRC_MODE"] = "gamepad"
    session.open("1-1")
    session.fail_when(nsmbu.left_course, "mario died")
    session.fail_when(nsmbu.left_pack("1-1"), "left 1-1")
    session.watch(quiet=8)
    wait_course()
    session.press("Plus", frames=10)
    time.sleep(1.0)
    drc_shot("probe-01-pause.png")
    session.touch(0.50, 0.66, frames=30)
    time.sleep(1.5)
    drc_shot("probe-02-change.png")
    dump_change_log()
    session.touch(0.50, 0.71, frames=30)
    time.sleep(2.0)
    drc_shot("probe-03-pickup.png")
    dump_change_log()
    session.press("A", frames=20)
    time.sleep(6.0)
    drc_shot("probe-04-after-a.png")
    dump_change_log()
    print(session.status(), flush=True)
    session.close()


if __name__ == "__main__":
    main()
