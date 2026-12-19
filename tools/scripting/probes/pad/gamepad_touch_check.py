"""GamePad touch, controller role logs, and hidden Settings type radios.

    nsmbu-agent py -s padrole probes/pad/gamepad_touch_check.py

Boots 1-1 with the GamePad picture filling the window.
Directed open starts as the GamePad player and creates the play log.
Plus opens the course pause sheet on that picture.
A GamePad touch on Continue must close the sheet.
Pause Change Controller must reach Boost Mode.
A later GamePad touch must still reach the game.
Settings → Controls must not list a controller-type radio.
KPAD channel 0 stays disconnected during 1 Player, then reads the
confirm pad for Change Controller pickup.
The check fails when the sheet stays up, when the role stays GamePad
player, when the log misses the role lines, or when Settings still
offers Wii U GamePad as a type choice.
"""

import os

from PIL import Image

import nsmbu
import tmpdir

OUT = tmpdir.path("gamepad-touch")
LOG = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "logs", "nsmbu.log")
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


def drc_shot(name):
    path = os.path.join(OUT, name)
    if os.path.isfile(path):
        os.remove(path)
    written = nsmbu.screenshot(path, drc=True)
    print(f"shot {written}", flush=True)
    return path


def pause_sheet_up(path):
    im = Image.open(path)
    w, h = im.size
    r, g, b = im.getpixel((w // 2, int(h * TOUCH_Y)))[:3]
    return r > 200 and g > 200 and b > 200


def switch_sheet_up(path):
    im = Image.open(path)
    w, h = im.size
    hr, hg, hb = im.getpixel((w // 2, int(h * TOUCH_Y)))[:3]
    r, g, b = im.getpixel((w // 2, int(h * SWITCH_Y)))[:3]
    blue = hr < 20 and 80 < hg < 130 and hb > 180
    white = r > 200 and g > 200 and b > 200
    return blue and white


def pickup_prompt_up(path):
    im = Image.open(path)
    w, h = im.size
    r, g, b = im.getpixel((w // 2, int(h * TOUCH_Y)))[:3]
    blue = r < 20 and 80 < g < 130 and b > 180
    return blue and not switch_sheet_up(path) and not pause_sheet_up(path)


def read_log():
    if not os.path.isfile(LOG):
        raise SystemExit(f"missing log {LOG}")
    with open(LOG, encoding="utf-8", errors="replace") as fh:
        return fh.read()


os.makedirs(OUT, exist_ok=True)
nsmbu.boot_settings(
    drcMode="gamepad",
    noclip=False,
    superStar=False,
    infiniteTime=True,
    audioMute=True,
    proController=True,
)
os.environ["NSMBU_DRC_MODE"] = "gamepad"
nsmbu.open("1-1")
nsmbu.wait_course(pack="1-1")
nsmbu.wait_frames(90)
nsmbu.fail_when(nsmbu.left_course, "mario died")
nsmbu.fail_when(nsmbu.left_pack("1-1"), "left 1-1")
nsmbu.press("Plus", frames=10)
paused = None
for _ in range(8):
    nsmbu.wait_frames(15)
    paused = drc_shot("01-pause.png")
    if pause_sheet_up(paused):
        break
else:
    nsmbu.close()
    raise SystemExit("pause sheet did not show Continue")
print(nsmbu.ui(), flush=True)
nsmbu.touch(TOUCH_X, TOUCH_Y, frames=30)
nsmbu.wait_frames(90)
after = drc_shot("02-after-touch.png")
print(nsmbu.status(), flush=True)
print(nsmbu.ui(), flush=True)
if pause_sheet_up(after):
    nsmbu.close()
    raise SystemExit("pause Continue stayed up after the GamePad touch")
nsmbu.press("Plus", frames=10)
pause_again = None
for _ in range(8):
    nsmbu.wait_frames(15)
    pause_again = drc_shot("03-pause-again.png")
    if pause_sheet_up(pause_again):
        break
else:
    nsmbu.close()
    raise SystemExit("second pause sheet did not show Continue")
nsmbu.touch(TOUCH_X, CHANGE_Y, frames=30)
change = None
for attempt in range(12):
    nsmbu.wait_frames(15)
    change = drc_shot("04-change-controller.png")
    if switch_sheet_up(change):
        break
    if attempt == 5 and pause_sheet_up(change):
        nsmbu.touch(TOUCH_X, CHANGE_Y, frames=30)
else:
    nsmbu.close()
    raise SystemExit("Change Controller sheet did not show the switch button")
nsmbu.touch(TOUCH_X, SWITCH_Y, frames=30)
pickup = None
saw_pickup = False
for _ in range(24):
    nsmbu.wait_frames(15)
    pickup = drc_shot("05-pick-up.png")
    if pickup_prompt_up(pickup):
        saw_pickup = True
        break
    if "[pad] role Boost Mode" in read_log():
        break
else:
    nsmbu.close()
    raise SystemExit("pickup prompt did not show after Change Controller")
if saw_pickup:
    nsmbu.press("A", frames=20)
switched = None
for _ in range(24):
    nsmbu.wait_frames(15)
    switched = drc_shot("06-after-switch.png")
    if "[pad] role Boost Mode" in read_log() and not pickup_prompt_up(switched):
        break
else:
    nsmbu.close()
    raise SystemExit("pickup prompt stayed up after Change Controller")
nsmbu.touch(0.40, 0.55, frames=30)
nsmbu.wait_frames(30)
boost = drc_shot("07-boost-touch.png")
print(nsmbu.status(), flush=True)
nsmbu.overlay_open("controls")
nsmbu.wait_frames(15)
overlay = nsmbu.overlay()
names = overlay.names()
print(overlay, flush=True)
controls = drc_shot("08-controls.png")
nsmbu.overlay_close()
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
if "[pad] kpad channel 0 reads player -1 (GamePad player)" not in log:
    raise SystemExit("KPAD channel 0 stayed connected during 1 Player")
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
nsmbu.close()
