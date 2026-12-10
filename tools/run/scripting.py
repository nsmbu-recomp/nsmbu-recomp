#!/usr/bin/env python3
"""Run one inline Python script against one live NSMBU debug game.

    just scripting -c 'open("1-1"); print(status())'
    just scripting - <<'PY'
    open("1-1")
    print(status())
    close()
    PY
"""
import json
import os
import re
import shutil
import socket
import subprocess
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools", "lib"))
import tmpdir

_open_file = open
LAUNCH = os.path.join(ROOT, "tools", "run", "launch.py")
FULL_SAVE_DIR = os.path.join(ROOT, "game", "scripting-save")
SAVE_FILES = (
    os.path.join("common", "rp_savedata.dat"),
    os.path.join("user", "rp_personal_savedata.dat"),
)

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

REMOVED = {
    "open",
    "status",
    "close",
    "leave",
    "press",
    "stick",
    "rstick",
    "screenshot",
    "log",
    "goto",
    "ui",
    "actors",
    "picture",
}

USAGE = """\
usage: just scripting [-s NAME] (-c SCRIPT | - | FILE)

  just scripting -c 'open("1-1"); print(status())'
  just scripting -s map -c 'open(); print(status())'
  just scripting -
"""

_session = "default"
_SESSION_RE = re.compile(r"[A-Za-z0-9][A-Za-z0-9._-]{0,31}")


class GameError(Exception):
    pass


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


def session_name():
    return _session


def set_session(name):
    """Select the game this process talks to. `default` is the unnamed session."""
    global _session
    if name is None or name == "" or name == "default":
        _session = "default"
        return
    if not _SESSION_RE.fullmatch(name):
        raise SystemExit(f"bad session name: {name}")
    _session = name


def agent_url_path():
    if _session == "default":
        return tmpdir.path("agent.url")
    return tmpdir.path(f"agent-{_session}.url")


def session_user_dir():
    """Save and log directory for a named session. The default session uses the normal tree."""
    if _session == "default":
        return None
    return os.path.join(ROOT, "nsmbu", "sessions", _session)


def session_save_dir():
    """Directory passed as `--save`. Named sessions keep it under their user tree."""
    user = session_user_dir()
    if user:
        return os.path.join(user, "save")
    return os.path.join(ROOT, "nsmbu", "sessions", "default", "save")


def save_from_launch(launch):
    for i, arg in enumerate(launch):
        if arg == "--save" and i + 1 < len(launch):
            return os.path.abspath(launch[i + 1])
        if str(arg).startswith("--save="):
            return os.path.abspath(str(arg).split("=", 1)[1])
    return None


def install_full_save(save_dir, source=None):
    """Copy the pristine 100% save into `save_dir`. The source stays unread by the game."""
    source = source or FULL_SAVE_DIR
    missing = [rel for rel in SAVE_FILES if not os.path.isfile(os.path.join(source, rel))]
    if missing:
        raise GameError("100% save missing " + ", ".join(missing) + f" in {source}")
    for rel in SAVE_FILES:
        dest = os.path.join(save_dir, rel)
        os.makedirs(os.path.dirname(dest), exist_ok=True)
        shutil.copy2(os.path.join(source, rel), dest)


def read_url():
    try:
        with _open_file(agent_url_path(), "r", encoding="utf-8") as f:
            return f.read().strip()
    except OSError:
        return ""


def timeout_for(cmd):
    if cmd in ("screenshot", "picture"):
        return 35
    return 15


def post(payload, timeout):
    url = read_url()
    if not url:
        raise GameError("game is not open")
    data = json.dumps(payload).encode()
    req = urllib.request.Request(url, data=data, headers={"Content-Type": "application/json"}, method="POST")
    try:
        with urllib.request.urlopen(req, timeout=timeout) as resp:
            return json.loads(resp.read().decode())
    except urllib.error.HTTPError as e:
        raw = e.read().decode()
        try:
            return json.loads(raw)
        except json.JSONDecodeError:
            raise GameError(raw or f"HTTP {e.code}")
    except urllib.error.URLError as e:
        raise GameError(f"game is not open: {e.reason}")


def probe_reply():
    """Return a status reply when the game answers, otherwise None."""
    if not read_url():
        return None
    try:
        reply = post({"cmd": "status"}, 2)
    except (GameError, TimeoutError, OSError):
        return None
    if reply.get("ok") is False:
        return None
    return reply


def listener_accepts():
    url = read_url()
    if not url:
        return False
    parsed = urllib.parse.urlparse(url)
    if not parsed.hostname or not parsed.port:
        return False
    try:
        with socket.create_connection((parsed.hostname, parsed.port), 0.3):
            return True
    except OSError:
        return False


def url_mtime():
    try:
        return os.stat(agent_url_path()).st_mtime_ns
    except OSError:
        return None


def wait_reply(deadline, since=None):
    while time.time() < deadline:
        if since is not None and url_mtime() == since:
            time.sleep(0.2)
            continue
        reply = probe_reply()
        if reply is not None:
            return reply
        time.sleep(0.2)
    return None


def _num(value):
    if isinstance(value, float) and value.is_integer():
        return str(int(value))
    return str(value)


def status_line(reply):
    line = f"frame={_num(reply.get('frame', 0))} step={_num(reply.get('step', 0))}"
    if reply.get("scene"):
        line += f" scene={reply['scene']}"
    for key in ("course", "map"):
        if key in reply:
            line += f" {key}={1 if reply[key] else 0}"
    if reply.get("pack"):
        line += f" pack={reply['pack']}"
    if reply.get("entering"):
        line += f" entering={reply['entering']}"
    player = reply.get("player")
    if isinstance(player, dict):
        line += f" player=({player.get('x')}, {player.get('y')}, {player.get('z')})"
    else:
        line += " player=none"
    return line


class Status:
    """One status reply. print(status()) uses the status line."""

    def __init__(self, reply):
        self.frame = reply.get("frame", 0)
        self.step = reply.get("step", 0)
        self.scene = reply.get("scene") or ""
        self.course = bool(reply.get("course"))
        self.map = bool(reply.get("map"))
        self.pack = reply.get("pack") or ""
        self.entering = reply.get("entering") or ""
        player = reply.get("player")
        self.player = player if isinstance(player, dict) else None
        self._line = status_line(reply)

    def __str__(self):
        return self._line

    def __repr__(self):
        return self._line


def format_ui(reply):
    head = f"overlay={1 if reply.get('overlay') else 0} menu={1 if reply.get('menu') else 0}"
    if "cursor" in reply:
        head += f" cursor={_num(reply['cursor'])}"
    if reply.get("tab"):
        head += f" tab={reply['tab']}"
    lines = [head]
    for button in reply.get("buttons") or []:
        mark = "*" if button.get("selected") else " "
        lines.append(f"{mark}{_num(button.get('index', 0))} {button.get('name', '')}")
    return "\n".join(lines)


def format_actors(reply):
    head = []
    if "power" in reply:
        head.append(f"power={_num(reply['power'])}")
    if reply.get("power_name"):
        head.append(f"power_name={reply['power_name']}")
    lines = [" ".join(head)] if head else []
    for actor in reply.get("actors") or []:
        lines.append(
            "profile={profile} x={x} y={y} z={z} vx={vx} vy={vy} vz={vz}".format(
                profile=_num(actor.get("profile", 0)),
                x=actor.get("x"),
                y=actor.get("y"),
                z=actor.get("z"),
                vx=actor.get("vx"),
                vy=actor.get("vy"),
                vz=actor.get("vz"),
            )
        )
    return "\n".join(lines) if lines else "actors=0"


def exchange(payload):
    reply = post(payload, timeout_for(payload["cmd"]))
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
    if not path:
        shot = "game-shot.png" if _session == "default" else f"game-shot-{_session}.png"
        path = tmpdir.path(shot)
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


def close():
    exchange({"cmd": "quit"})
    return "closed"


def open(*launch):
    """Start one muted debug game, or attach when one is already listening."""
    launch = [str(arg) for arg in launch]
    if launch and launch[0] == "--":
        launch = launch[1:]
    deadline = time.time() + 90
    if listener_accepts():
        reply = wait_reply(deadline)
        if reply is None:
            raise GameError("game did not answer")
        if launch:
            raise GameError("game already open; use goto")
        return Status(reply)
    os.makedirs(os.path.dirname(agent_url_path()), exist_ok=True)
    started = url_mtime()
    err_name = "game-open.err" if _session == "default" else f"game-open-{_session}.err"
    err_path = tmpdir.path(err_name)
    env = os.environ.copy()
    env["NSMBU_NO_AUDIO"] = "1"
    user = session_user_dir()
    if user:
        os.makedirs(user, exist_ok=True)
        env["NSMBU_USER_DIR"] = user
        env["NSMBU_SESSION"] = _session
    save = save_from_launch(launch) or session_save_dir()
    install_full_save(save)
    if save_from_launch(launch) is None:
        launch = ["--save", save, *launch]
    with _open_file(err_path, "w", encoding="utf-8") as err:
        proc = subprocess.Popen(
            [sys.executable, LAUNCH, *launch],
            cwd=ROOT,
            env=env,
            start_new_session=True,
            stdout=err,
            stderr=subprocess.STDOUT,
        )
    while time.time() < deadline:
        code = proc.poll()
        if code is not None:
            tail = ""
            try:
                with _open_file(err_path, "r", encoding="utf-8", errors="replace") as err:
                    tail = err.read()[-2000:].strip()
            except OSError:
                pass
            raise GameError(tail or f"game exited {code}")
        if url_mtime() != started:
            reply = probe_reply()
            if reply is not None:
                return Status(reply)
        time.sleep(0.2)
    raise GameError("game did not listen")


def script_namespace():
    return {
        "__name__": "__game__",
        "open": open,
        "close": close,
        "status": status,
        "press": press,
        "stick": stick,
        "rstick": rstick,
        "screenshot": screenshot,
        "log": log,
        "leave": leave,
        "goto": goto,
        "ui": ui,
        "actors": actors,
        "picture": picture,
        "GameError": GameError,
    }


def run_source(source, filename="<script>"):
    exec(compile(source, filename, "exec"), script_namespace())


def take_session(argv):
    """Pull `-s NAME` off the front of the command. The name selects one running game."""
    out = []
    i = 0
    while i < len(argv):
        arg = argv[i]
        if arg in ("-s", "--session"):
            if i + 1 >= len(argv):
                raise SystemExit("just scripting -s needs a session name")
            set_session(argv[i + 1])
            i += 2
            continue
        if arg.startswith("--session="):
            set_session(arg.split("=", 1)[1])
            i += 1
            continue
        out.append(arg)
        i += 1
    return out


def main(argv=None):
    argv = take_session(list(sys.argv[1:] if argv is None else argv))
    if not argv or argv[0] in ("-h", "--help"):
        print(USAGE, end="")
        return
    if argv[0] in REMOVED:
        raise SystemExit("the game CLI is gone; pass a script with -c, -, or a file path")
    if argv[0] == "-c":
        if len(argv) != 2:
            raise SystemExit("just scripting -c needs one script")
        source = argv[1]
        filename = "<command>"
    elif argv[0] == "-":
        if len(argv) != 1:
            raise SystemExit(USAGE)
        source = sys.stdin.read()
        filename = "<stdin>"
    elif len(argv) == 1 and not argv[0].startswith("-"):
        filename = argv[0]
        with _open_file(filename, "r", encoding="utf-8") as f:
            source = f.read()
    else:
        raise SystemExit(USAGE)
    try:
        run_source(source, filename)
    except GameError as e:
        raise SystemExit(str(e))


if __name__ == "__main__":
    main()
