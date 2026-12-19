"""Probe pause Change Controller and Boost Mode GamePad touch.

    python tools/scripting/boost_role_probe.py -s padrole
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


def write_settings():
    user = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", session.name)
    os.makedirs(user, exist_ok=True)
    src = os.path.join(nsmbu.ROOT, "nsmbu", "settings.ini")
    dst = os.path.join(user, "settings.ini")
    lines = []
    if os.path.isfile(src):
        with open(src, encoding="utf-8") as fh:
            lines = fh.readlines()
    keys = {
        "drcMode": "gamepad",
        "noclip": "0",
        "superStar": "0",
        "infiniteTime": "1",
        "audioMute": "1",
        "proController": "1",
    }
    seen = set()
    out = []
    for line in lines:
        key = line.split("=", 1)[0]
        if key in keys:
            out.append(f"{key}={keys[key]}\n")
            seen.add(key)
        else:
            out.append(line)
    for key, value in keys.items():
        if key not in seen:
            out.append(f"{key}={value}\n")
    with open(dst, "w", encoding="utf-8") as fh:
        fh.writelines(out)


def main():
    os.makedirs(OUT, exist_ok=True)
    write_settings()
    os.environ["NSMBU_DRC_MODE"] = "gamepad"
    session.open("1-1")
    wait_course()
    session.press("Plus", frames=10)
    time.sleep(1.0)
    drc_shot("04-pause-again.png")
    session.touch(0.50, 0.66, frames=30)
    time.sleep(1.5)
    drc_shot("05-change-controller.png")
    print(session.status(), flush=True)
    session.touch(0.50, 0.71, frames=30)
    time.sleep(1.5)
    drc_shot("06-after-switch.png")
    print(session.status(), flush=True)
    session.press("A", frames=20)
    time.sleep(1.5)
    drc_shot("07-after-a.png")
    print(session.status(), flush=True)
    session.touch(0.40, 0.55, frames=30)
    time.sleep(1.0)
    drc_shot("08-boost-touch.png")
    with open(LOG, encoding="utf-8", errors="replace") as fh:
        log = fh.read()
    for line in log.splitlines():
        if line.startswith("[pad]") or line.startswith("[vpad]") or "script touch" in line or "play-log ptr" in line:
            print(line, flush=True)
    session.close()


if __name__ == "__main__":
    main()
