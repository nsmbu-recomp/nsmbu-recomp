"""One command to the live game, and the calls a script makes most."""
import os
import time

from . import paths, sessions, transport
from .errors import GameError
from .formatting import Overlay, Status, format_actors, format_ui

BUTTONS = {
    "A": 0x8000,
    "B": 0x4000,
    "X": 0x2000,
    "Y": 0x1000,
    "L": 0x0020,
    "R": 0x0010,
    "ZL": 0x0080,
    "ZR": 0x0040,
    "Plus": 0x0008,
    "Minus": 0x0004,
    "Home": 0x0002,
    "Up": 0x0200,
    "Down": 0x0100,
    "Left": 0x0800,
    "Right": 0x0400,
}


def button_bits(token):
    if isinstance(token, int) and not isinstance(token, bool):
        return token
    token = str(token)
    if token in BUTTONS:
        return BUTTONS[token]
    try:
        return int(token, 16)
    except ValueError:
        raise GameError(f"unknown button: {token}")


def exchange(payload):
    reply = transport.post(payload, transport.timeout_for(payload["cmd"]))
    if reply.get("ok") is False:
        raise GameError(reply.get("error") or "failed")
    return reply


def status():
    return Status(exchange({"cmd": "status"}))


def debug_dump():
    """Write debug.txt (same as pressing L) and return its path."""
    reply = exchange({"cmd": "debug_dump"})
    return reply.get("path") or ""


def press(button, frames=20):
    payload = {"cmd": "press", "bits": button_bits(button)}
    if frames is not None:
        payload["frames"] = int(frames)
    exchange(payload)


def _hold_stick(cmd, x, y, frames):
    payload = {"cmd": cmd, "x": float(x), "y": float(y)}
    if frames is not None:
        payload["frames"] = int(frames)
    exchange(payload)


def stick(x, y, frames=20):
    _hold_stick("stick", x, y, frames)


def rstick(x, y, frames=20):
    _hold_stick("rstick", x, y, frames)


def screenshot(path=None):
    name = sessions.session_name()
    if not path:
        shot = "game-shot.png" if name == "default" else f"game-shot-{name}.png"
        path = paths._temp(shot)
    else:
        path = os.path.abspath(path)
    reply = exchange({"cmd": "screenshot", "path": path})
    return reply.get("path") or path


def log(tag=None, lines=40):
    payload = {"cmd": "log", "lines": int(lines)}
    if tag:
        payload["tag"] = tag
    reply = exchange(payload)
    kept = reply.get("lines") or []
    return "\n".join(str(line) for line in kept[-int(lines):])


def leave():
    exchange({"cmd": "leave"})


def goto(place, area=None, entrance=None):
    """Load a place. Optional area (1-4 = courseN.bin) and entrance (NextGoto id)."""
    payload = {"cmd": "goto", "place": place}
    if area is not None:
        payload["area"] = int(area)
    if entrance is not None:
        payload["entrance"] = int(entrance)
    exchange(payload)


def teleport(x, y, z=None, player=0):
    """Snap the player to world coordinates. Omit z to keep the current height."""
    if z is None:
        snap = status()
        if not snap.player:
            raise GameError("no player")
        z = snap.player["z"]
    payload = {
        "cmd": "teleport",
        "x": float(x),
        "y": float(y),
        "z": float(z),
        "player": int(player),
    }
    exchange(payload)


def ui():
    return format_ui(exchange({"cmd": "ui"}))


def overlay():
    """Return the settings overlay state and its clickable controls."""
    return Overlay(exchange({"cmd": "overlay"}))


def overlay_open(tab=None):
    """Open the settings overlay. A tab id such as "cheats" selects that tab."""
    payload = {"cmd": "overlay_open"}
    if tab:
        payload["tab"] = tab
    exchange(payload)


def overlay_close():
    exchange({"cmd": "overlay_close"})


def overlay_click(name=None, x=None, y=None, timeout=5):
    """Click a control by name, or a point in the TV window given as 0..1.

    A name is resolved against the controls drawn in the last frame, so this
    retries while the overlay opens or a tab draws.
    """
    if name is not None:
        deadline = time.time() + float(timeout)
        while True:
            try:
                exchange({"cmd": "overlay_click", "name": name})
                return
            except GameError as e:
                if "no overlay control" not in str(e) or time.time() >= deadline:
                    raise
            time.sleep(0.1)
    if x is None or y is None:
        raise GameError("overlay_click needs a name or x and y")
    exchange({"cmd": "overlay_click", "x": float(x), "y": float(y)})


def setting(key, value):
    """Set one settings.ini key and apply it live. Does not open Settings.

    Keys match the session settings.ini names (noclip, cheatsEnabled,
    infiniteTime, superStar, …). Bools become "1"/"0".
    """
    exchange({"cmd": "setting", "key": str(key), "value": value})


def settings(**values):
    """Set several settings.ini keys without opening the Settings overlay.

    Example: nsmbu.settings(cheatsEnabled=True, noclip=False, superStar=False)
    """
    if not values:
        raise GameError("settings needs at least one key")
    exchange({"cmd": "settings", "values": values})


def actors(limit=None, radius=None):
    payload = {"cmd": "actors"}
    if limit is not None:
        payload["limit"] = int(limit)
    if radius is not None:
        payload["radius"] = float(radius)
    return format_actors(exchange(payload))


def picture(*paths):
    if not paths:
        raise GameError("picture needs paths")
    reply = exchange({"cmd": "picture", "paths": [os.path.abspath(path) for path in paths]})
    return "\n".join(str(path) for path in reply.get("paths") or [])
