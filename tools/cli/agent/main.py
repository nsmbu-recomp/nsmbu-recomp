"""Parse nsmbu-agent argv and dispatch one command."""
import argparse
import sys

from .envelope import emit, emit_error
from .errors import CliError, EXIT_OK, EXIT_USAGE
from .live import (
    cmd_actors_list,
    cmd_log_get,
    cmd_overlay_click,
    cmd_overlay_close,
    cmd_overlay_get,
    cmd_overlay_open,
    cmd_pad_press,
    cmd_pad_stick,
    cmd_picture_take,
    cmd_place_goto,
    cmd_place_leave,
    cmd_player_connect,
    cmd_player_disconnect,
    cmd_player_list,
    cmd_player_teleport,
    cmd_screenshot_take,
    cmd_session_list,
    cmd_session_start,
    cmd_session_status,
    cmd_session_stop,
    cmd_settings_set,
    cmd_status_get,
    cmd_ui_get,
    cmd_wait_scene,
)
from .schema import cmd_schema, cmd_skills
from .scripting import cmd_py, cmd_script_list, cmd_script_run

HELP = """nsmbu-agent: drive one live NSMBU debug game.

Usage:
  python3 tools/cli/nsmbu_agent.py -s NAME [--json] <noun> <verb> [args]

Session: -s NAME   JSON: --json   Fields: --fields a,b
Exit: 0 ok, 1 game, 2 usage, 4 not found, 5 conflict

Examples:
  python3 tools/cli/nsmbu_agent.py -s play session start --open 1-1 --json
  python3 tools/cli/nsmbu_agent.py -s play status get --json
  python3 tools/cli/nsmbu_agent.py -s play py -c 'print(nsmbu.status())'
  python3 tools/cli/nsmbu_agent.py -s play session stop --json

Run schema for one command contract, or skills for the workflow.
"""


class Opts:
    def __init__(self):
        self.session = "default"
        self.json = False
        self.jsonl = False
        self.fields = None
        self.non_interactive = True
        self.request_id = None
        self.dry_run = False
        self.open_pack = None
        self.area = None
        self.entrance = None
        self.button = None
        self.frames = 20
        self.x = None
        self.y = None
        self.z = None
        self.scene = None
        self.pack = None
        self.timeout = 180
        self.path = None
        self.paths = []
        self.tag = None
        self.lines = 40
        self.limit = None
        self.radius = None
        self.tab = None
        self.name = None
        self.pairs = []
        self.place = None
        self.file = None
        self.args = []
        self.code = None
        self.resource = None
        self.action = None
        self.command = "help"
        self.pad_player = 1
        self.slot_player = None
        self.join = False


def take_globals(argv):
    opts = Opts()
    rest = []
    i = 0
    while i < len(argv):
        arg = argv[i]
        if arg in ("-h", "--help") and not rest:
            opts.command = "help"
            return opts, []
        if arg in ("-s", "--session"):
            if i + 1 >= len(argv):
                raise CliError("usage: -s NAME", code="USAGE", exit_code=EXIT_USAGE)
            opts.session = argv[i + 1]
            i += 2
            continue
        if arg == "--json":
            opts.json = True
            i += 1
            continue
        if arg == "--jsonl":
            opts.jsonl = True
            opts.json = True
            i += 1
            continue
        if arg == "--fields":
            if i + 1 >= len(argv):
                raise CliError("usage: --fields a,b", code="USAGE", exit_code=EXIT_USAGE)
            opts.fields = argv[i + 1]
            i += 2
            continue
        if arg in ("--non-interactive", "--no-input"):
            opts.non_interactive = True
            i += 1
            continue
        if arg == "--request-id":
            if i + 1 >= len(argv):
                raise CliError("usage: --request-id ID", code="USAGE", exit_code=EXIT_USAGE)
            opts.request_id = argv[i + 1]
            i += 2
            continue
        rest.append(arg)
        i += 1
    return opts, rest


def parse_command(opts, rest):
    if not rest:
        opts.command = "help"
        return opts
    noun = rest[0]
    if noun in ("-h", "--help"):
        opts.command = "help"
        return opts
    if noun == "skills":
        opts.command = "skills"
        return opts
    if noun == "py":
        return parse_py(opts, rest[1:])
    if noun == "schema":
        opts.command = "schema"
        opts.resource = rest[1] if len(rest) > 1 else None
        opts.action = rest[2] if len(rest) > 2 else None
        return opts
    if len(rest) < 2:
        raise CliError(
            f"usage: {noun} <verb>",
            code="USAGE",
            exit_code=EXIT_USAGE,
            suggested_action="Run --help.",
        )
    verb = rest[1]
    args = rest[2:]
    opts.command = f"{noun}.{verb}"
    parser = argparse.ArgumentParser(prog=f"nsmbu-agent {noun} {verb}", add_help=True)
    try:
        configure(parser, opts.command)
        parsed = parser.parse_args(args)
    except SystemExit as exc:
        raise CliError(
            f"usage error for {opts.command}",
            code="USAGE",
            exit_code=EXIT_USAGE,
            suggested_action=f"Run {noun} {verb} --help.",
        ) from exc
    for key, value in vars(parsed).items():
        setattr(opts, key, value)
    return opts


def parse_py(opts, args):
    opts.command = "py"
    parser = argparse.ArgumentParser(prog="nsmbu-agent py")
    parser.add_argument("-c", dest="code")
    parser.add_argument("file", nargs="?")
    try:
        parsed = parser.parse_args(args)
    except SystemExit as exc:
        raise CliError(
            "usage: py -c CODE | py FILE | py -",
            code="USAGE",
            exit_code=EXIT_USAGE,
        ) from exc
    opts.code = parsed.code
    opts.file = parsed.file
    return opts


def configure(parser, command):
    if command == "session.start":
        parser.add_argument("--open", dest="open_pack")
        parser.add_argument("--area", type=int)
        parser.add_argument("--entrance", type=int)
        parser.add_argument("--dry-run", action="store_true")
    elif command == "session.stop":
        parser.add_argument("--dry-run", action="store_true")
    elif command == "pad.press":
        parser.add_argument("button")
        parser.add_argument("--frames", type=int, default=20)
        parser.add_argument("--player", type=int, dest="pad_player", default=1)
    elif command in ("pad.stick", "pad.rstick"):
        parser.add_argument("x", type=float)
        parser.add_argument("y", type=float)
        parser.add_argument("--frames", type=int, default=20)
        parser.add_argument("--player", type=int, dest="pad_player", default=1)
    elif command == "wait.scene":
        parser.add_argument("scene")
        parser.add_argument("--pack")
        parser.add_argument("--timeout", type=float, default=180)
    elif command == "screenshot.take":
        parser.add_argument("path", nargs="?")
    elif command == "picture.take":
        parser.add_argument("paths", nargs="+")
    elif command == "log.get":
        parser.add_argument("--tag")
        parser.add_argument("--lines", type=int, default=40)
    elif command == "actors.list":
        parser.add_argument("--limit", type=int)
        parser.add_argument("--radius", type=float)
    elif command == "overlay.open":
        parser.add_argument("tab", nargs="?")
    elif command == "overlay.click":
        parser.add_argument("name", nargs="?")
        parser.add_argument("--x", type=float)
        parser.add_argument("--y", type=float)
    elif command == "settings.set":
        parser.add_argument("pairs", nargs="+")
    elif command == "place.goto":
        parser.add_argument("place")
        parser.add_argument("--area", type=int)
        parser.add_argument("--entrance", type=int)
    elif command == "player.teleport":
        parser.add_argument("x", type=float)
        parser.add_argument("y", type=float)
        parser.add_argument("z", type=float, nargs="?")
    elif command == "player.connect":
        parser.add_argument("slot_player", type=int, dest="slot_player")
        parser.add_argument("--join", action="store_true")
    elif command == "player.disconnect":
        parser.add_argument("slot_player", type=int, dest="slot_player")
    elif command == "player.list":
        return
    elif command == "script.run":
        parser.add_argument("file")
        parser.add_argument("args", nargs=argparse.REMAINDER)
    elif command in (
        "session.status",
        "session.list",
        "status.get",
        "ui.get",
        "overlay.get",
        "overlay.close",
        "place.leave",
        "player.list",
        "script.list",
    ):
        return
    else:
        raise CliError(
            f"unknown command: {command}",
            code="USAGE",
            exit_code=EXIT_USAGE,
            suggested_action="Run --help.",
        )


HANDLERS = {
    "session.start": cmd_session_start,
    "session.status": cmd_session_status,
    "session.stop": cmd_session_stop,
    "session.list": cmd_session_list,
    "status.get": cmd_status_get,
    "pad.press": cmd_pad_press,
    "pad.stick": lambda opts: cmd_pad_stick(opts, right=False),
    "pad.rstick": lambda opts: cmd_pad_stick(opts, right=True),
    "wait.scene": cmd_wait_scene,
    "screenshot.take": cmd_screenshot_take,
    "picture.take": cmd_picture_take,
    "log.get": cmd_log_get,
    "actors.list": cmd_actors_list,
    "ui.get": cmd_ui_get,
    "overlay.get": cmd_overlay_get,
    "overlay.open": cmd_overlay_open,
    "overlay.click": cmd_overlay_click,
    "overlay.close": cmd_overlay_close,
    "settings.set": cmd_settings_set,
    "place.goto": cmd_place_goto,
    "place.leave": cmd_place_leave,
    "player.connect": cmd_player_connect,
    "player.disconnect": cmd_player_disconnect,
    "player.list": cmd_player_list,
    "player.teleport": cmd_player_teleport,
    "script.list": cmd_script_list,
    "script.run": cmd_script_run,
    "py": cmd_py,
    "schema": cmd_schema,
    "skills": cmd_skills,
}


def dispatch(opts):
    if opts.command == "help":
        print(HELP.rstrip())
        return EXIT_OK
    handler = HANDLERS.get(opts.command)
    if handler is None:
        raise CliError(
            f"unknown command: {opts.command}",
            code="USAGE",
            exit_code=EXIT_USAGE,
            suggested_action="Run --help.",
        )
    data, human = handler(opts)
    meta = None
    if isinstance(data, list):
        meta = {"count": len(data), "nextCursor": None, "truncated": False}
    emit(opts, opts.command, data=data, human=human, meta=meta)
    return EXIT_OK


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    opts = Opts()
    try:
        opts, rest = take_globals(argv)
        if opts.request_id:
            print(f"request-id={opts.request_id}", file=sys.stderr)
        parse_command(opts, rest)
        return dispatch(opts)
    except CliError as error:
        emit_error(opts, getattr(opts, "command", "help"), error)
        return error.exit_code
