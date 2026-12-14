"""One command to the live game, and the calls a script makes most."""
import os

from . import paths, sessions, transport
from .errors import GameError
from .formatting import Status, format_actors, format_ui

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


def goto(place):
    exchange({"cmd": "goto", "place": place})


def ui():
    return format_ui(exchange({"cmd": "ui"}))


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
