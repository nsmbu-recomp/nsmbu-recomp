#!/usr/bin/env python3
"""Drive one live NSMBU debug game. Agents load `skills get core` before the first command."""
import argparse
import json
import os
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

LAUNCH = os.path.join(ROOT, "tools", "run", "launch.py")
SKILLS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "cli_skills")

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
    if token in BUTTONS:
        return BUTTONS[token]
    try:
        return int(token, 16)
    except ValueError:
        raise SystemExit(f"unknown button: {token}")


def agent_url_path():
    return tmpdir.path("agent.url")


def read_url():
    try:
        with open(agent_url_path(), "r", encoding="utf-8") as f:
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
        raise urllib.error.URLError("game is not open")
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
            raise SystemExit(raw or f"HTTP {e.code}")


def probe():
    """Return 'up' when status succeeds, otherwise 'down'."""
    if not read_url():
        return "down"
    try:
        reply = post({"cmd": "status"}, 2)
    except (urllib.error.URLError, TimeoutError, OSError):
        return "down"
    if reply.get("ok") is False:
        return "down"
    return "up"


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


def wait_until_up(deadline, since=None):
    while time.time() < deadline:
        if since is not None and url_mtime() == since:
            time.sleep(0.2)
            continue
        if probe() == "up":
            return True
        time.sleep(0.2)
    return False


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


def format_reply(cmd, reply):
    if cmd == "status":
        return status_line(reply)
    if cmd == "ui":
        return format_ui(reply)
    if cmd == "actors":
        return format_actors(reply)
    if cmd == "log":
        return "\n".join(str(line) for line in reply.get("lines") or [])
    if cmd == "screenshot":
        return reply.get("path") or ""
    if cmd == "picture":
        return "\n".join(str(path) for path in reply.get("paths") or [])
    if cmd == "quit":
        return "closed"
    return "ok"


def add_frames(parser):
    parser.add_argument("--frames", type=int, default=None)


def parser():
    main = argparse.ArgumentParser(
        prog="cli",
        description="Drive the live NSMBU debug game. Start with: python3 tools/run/cli.py skills get core",
    )
    sub = main.add_subparsers(dest="command", required=True)

    open_cmd = sub.add_parser("open", help="start the muted debug game")
    open_cmd.add_argument("launch", nargs=argparse.REMAINDER, help="arguments for tools/run/launch.py")

    sub.add_parser("status", help="print frame, scene, course, map, and player")
    sub.add_parser("close", help="quit the game")
    sub.add_parser("leave", help="leave the course")

    press = sub.add_parser("press", help="hold a button")
    press.add_argument("button")
    add_frames(press)

    for name, help_text in (("stick", "hold the left stick"), ("rstick", "hold the right stick")):
        stick = sub.add_parser(name, help=help_text)
        stick.add_argument("x", type=float)
        stick.add_argument("y", type=float)
        add_frames(stick)

    shot = sub.add_parser("screenshot", help="write the TV picture")
    shot.add_argument("path", nargs="?")

    log = sub.add_parser("log", help="print recent log lines")
    log.add_argument("--tag", default=None)
    log.add_argument("--lines", type=int, default=40)

    goto = sub.add_parser("goto", help="open a place")
    goto.add_argument("target")

    sub.add_parser("ui", help="print UI hit targets")

    actors = sub.add_parser("actors", help="print nearby actors")
    actors.add_argument("--limit", type=int, default=None)
    actors.add_argument("--radius", type=float, default=None)

    picture = sub.add_parser("picture", help="write TV frames")
    picture.add_argument("paths", nargs="+")

    skills = sub.add_parser("skills", help="list or print a guide")
    skills_sub = skills.add_subparsers(dest="skills_command", required=True)
    skills_sub.add_parser("list", help="list guides")
    get = skills_sub.add_parser("get", help="print a guide")
    get.add_argument("name")
    path = skills_sub.add_parser("path", help="print a guide path")
    path.add_argument("name", nargs="?")
    return main


def game_payload(argv):
    """Return (command, payload) for a command that talks to the game."""
    args = parser().parse_args(argv)
    cmd = args.command
    payload = {"cmd": cmd}
    if cmd == "press":
        payload["bits"] = button_bits(args.button)
        if args.frames is not None:
            payload["frames"] = args.frames
    elif cmd in ("stick", "rstick"):
        payload["x"] = args.x
        payload["y"] = args.y
        if args.frames is not None:
            payload["frames"] = args.frames
    elif cmd == "screenshot":
        payload["path"] = os.path.abspath(args.path) if args.path else tmpdir.path("cli-shot.png")
    elif cmd == "log":
        if args.tag:
            payload["tag"] = args.tag
        payload["lines"] = args.lines
    elif cmd == "goto":
        payload["cmd"] = "goto"
        payload["place"] = args.target
    elif cmd == "actors":
        if args.limit is not None:
            payload["limit"] = args.limit
        if args.radius is not None:
            payload["radius"] = args.radius
    elif cmd == "picture":
        if not args.paths:
            raise SystemExit("picture needs paths")
        payload["paths"] = [os.path.abspath(path) for path in args.paths]
    elif cmd == "close":
        payload["cmd"] = "quit"
    elif cmd in ("status", "leave", "ui"):
        pass
    else:
        raise SystemExit(f"not a game command: {cmd}")
    return cmd, payload


def skill_names():
    if not os.path.isdir(SKILLS):
        return []
    names = []
    for name in sorted(os.listdir(SKILLS)):
        if name.endswith(".md"):
            names.append(name[:-3])
    return names


def skill_file(name):
    path = os.path.join(SKILLS, name + ".md")
    if not os.path.isfile(path):
        raise SystemExit(f"unknown guide: {name}")
    return path


def show_reply(cmd, reply, limit=None):
    if reply.get("ok") is False:
        raise SystemExit(reply.get("error") or "failed")
    if cmd == "log" and limit:
        reply = dict(reply)
        reply["lines"] = (reply.get("lines") or [])[-limit:]
    text = format_reply("quit" if cmd == "close" else cmd, reply)
    if text:
        print(text)


def cmd_open(launch):
    if launch and launch[0] == "--":
        launch = launch[1:]
    deadline = time.time() + 90
    if listener_accepts():
        if not wait_until_up(deadline):
            raise SystemExit("game did not answer")
        if launch:
            raise SystemExit("game already open; use goto")
        print("open")
        return
    os.makedirs(os.path.dirname(agent_url_path()), exist_ok=True)
    started = url_mtime()
    err_path = tmpdir.path("cli-open.err")
    env = os.environ.copy()
    env["NSMBU_NO_AUDIO"] = "1"
    with open(err_path, "w", encoding="utf-8") as err:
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
                with open(err_path, "r", encoding="utf-8", errors="replace") as err:
                    tail = err.read()[-2000:].strip()
            except OSError:
                pass
            raise SystemExit(tail or f"game exited {code}")
        if url_mtime() != started and probe() == "up":
            print("open")
            return
        time.sleep(0.2)
    raise SystemExit("game did not listen")


def main(argv=None):
    args = parser().parse_args(argv)
    if args.command == "skills":
        if args.skills_command == "list":
            for name in skill_names():
                print(name)
            return
        if args.skills_command == "path":
            print(skill_file(args.name) if args.name else SKILLS)
            return
        with open(skill_file(args.name), "r", encoding="utf-8") as guide:
            sys.stdout.write(guide.read())
        return
    if args.command == "open":
        cmd_open(args.launch)
        return
    cmd, payload = game_payload(argv if argv is not None else sys.argv[1:])
    try:
        reply = post(payload, timeout_for(payload["cmd"]))
    except urllib.error.URLError as e:
        raise SystemExit(f"game is not open: {e.reason}")
    limit = payload.get("lines") if payload.get("cmd") == "log" else None
    show_reply(cmd, reply, limit)


if __name__ == "__main__":
    main()
