"""GamePad touch, controller role logs, and hidden Settings type radios.

    python tools/scripting/gamepad_touch_check.py -s padrole

Boots 1-1 with the GamePad picture filling the window.
Directed open starts as the GamePad player and creates the play log.
Plus opens the course pause sheet on that picture.
A GamePad touch on Continue must close the sheet.
Pause Change Controller must reach Boost Mode.
A later GamePad touch must still reach the game.
Settings → Controls must not list a controller-type radio.
The check fails when the sheet stays up, when the role stays GamePad
player, when the log misses the role lines, or when Settings still
offers Wii U GamePad as a type choice.
"""

import os
import sys
import time

from PIL import Image

import nsmbu

sys.path.insert(0, os.path.join(nsmbu.ROOT, "tools", "lib"))
import tmpdir

session = nsmbu.session("padrole")
OUT = tmpdir.path("gamepad-touch")
LOG = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", session.name, "logs", "nsmbu.log")
# Continue sits on the top white button of the GamePad pause sheet.
TOUCH_X = 0.50
TOUCH_Y = 0.23
# Change Controller is the lower pause button. The next sheet offers the switch.
CHANGE_Y = 0.66
SWITCH_Y = 0.71
TYPE_RADIOS = (
    "Wii U GamePad",
    "Wii U Pro Controller",
    "Wii Remote",
    "Keyboard and controllers act as",
)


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
    if os.path.isfile(path):
        os.remove(path)
    session.exchange({"cmd": "screenshot", "path": path, "drc": True})
    print(f"shot {path}", flush=True)
    return path


def pause_sheet_up(path):
    im = Image.open(path)
    w, h = im.size
    r, g, b = im.getpixel((w // 2, int(h * TOUCH_Y)))[:3]
    return r > 200 and g > 200 and b > 200


def pickup_prompt_up(path):
    im = Image.open(path)
    w, h = im.size
    r, g, b = im.getpixel((w // 2, int(h * TOUCH_Y)))[:3]
    return r < 20 and 80 < g < 130 and b > 180


def read_log():
    if not os.path.isfile(LOG):
        raise SystemExit(f"missing log {LOG}")
    with open(LOG, encoding="utf-8", errors="replace") as fh:
        return fh.read()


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
    session.fail_when(nsmbu.left_course, "mario died")
    session.fail_when(nsmbu.left_pack("1-1"), "left 1-1")
    session.press("Plus", frames=10)
    time.sleep(1.0)
    paused = drc_shot("01-pause.png")
    print(session.ui(), flush=True)
    if not pause_sheet_up(paused):
        session.close()
        raise SystemExit("pause sheet did not show Continue")
    session.touch(TOUCH_X, TOUCH_Y, frames=30)
    time.sleep(1.0)
    after = drc_shot("02-after-touch.png")
    print(session.status(), flush=True)
    print(session.ui(), flush=True)
    if pause_sheet_up(after):
        session.close()
        raise SystemExit("pause Continue stayed up after the GamePad touch")
    session.press("Plus", frames=10)
    time.sleep(1.0)
    pause_again = drc_shot("03-pause-again.png")
    if not pause_sheet_up(pause_again):
        session.close()
        raise SystemExit("second pause sheet did not show Continue")
    session.touch(TOUCH_X, CHANGE_Y, frames=30)
    time.sleep(1.5)
    change = drc_shot("04-change-controller.png")
    session.touch(TOUCH_X, SWITCH_Y, frames=30)
    time.sleep(1.5)
    pickup = drc_shot("05-pick-up.png")
    session.press("A", frames=20)
    time.sleep(6.0)
    switched = drc_shot("06-after-switch.png")
    if pickup_prompt_up(switched):
        session.close()
        raise SystemExit("pickup prompt stayed up after Change Controller")
    session.touch(0.40, 0.55, frames=30)
    time.sleep(1.0)
    boost = drc_shot("07-boost-touch.png")
    print(session.status(), flush=True)
    session.overlay_open("controls")
    time.sleep(0.5)
    overlay = session.overlay()
    names = overlay.names()
    print(overlay, flush=True)
    controls = drc_shot("08-controls.png")
    session.overlay_close()
    log = read_log()
    print(log[-4000:], flush=True)
    print(
        f"pause={paused} after={after} pause_again={pause_again} "
        f"change={change} pickup={pickup} switched={switched} "
        f"boost={boost} controls={controls}",
        flush=True,
    )
    if "[pad] disc controllers:" not in log:
        raise SystemExit("log never named the disc controllers")
    if "[pad] directed open: GamePad player" not in log:
        raise SystemExit("directed open did not start as the GamePad player")
    if "play-log ptr=00000000" in log and "[pad] directed open: created play log" not in log:
        raise SystemExit("play log stayed empty after directed open")
    if "[pad] role GamePad player" not in log:
        raise SystemExit("log never named the GamePad player role")
    if "[pad] role Boost Mode" not in log:
        raise SystemExit("Change Controller never reached Boost Mode")
    if "[pad] kpad channel 0 reads player 0" not in log:
        raise SystemExit("KPAD channel 0 never read the confirm pad")
    if "[vpad] deliver samples" not in log:
        raise SystemExit("VPAD never logged sample delivery")
    if "[vpad] deliver samples role=Boost Mode" not in log:
        raise SystemExit("VPAD never delivered samples in Boost Mode")
    if "skip samples" in log or "no samples" in log:
        raise SystemExit("VPAD skipped samples")
    if "[display] script touch 1" not in log:
        raise SystemExit("script touch never logged")
    if log.count("[vpad] touch 1") < 2:
        raise SystemExit("VPAD never reported both GamePad touches")
    for name in TYPE_RADIOS:
        if name in names:
            raise SystemExit(f"Settings still offers controller type {name}")
    session.close()


if __name__ == "__main__":
    main()
