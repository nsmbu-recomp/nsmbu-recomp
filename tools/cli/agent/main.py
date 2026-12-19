"""Parse nsmbu-agent argv and dispatch one command."""
import argparse
import sys

from .envelope import emit, emit_error
from .errors import CliError, EXIT_OK, EXIT_USAGE
from .live import (
    cmd_actors_list,
    cmd_actors_profile,
    cmd_boss_demo,
    cmd_debug_dump,
    cmd_exchange_send,
    cmd_log_get,
    cmd_overlay_click,
    cmd_overlay_close,
    cmd_overlay_get,
    cmd_overlay_open,
    cmd_pad_press,
    cmd_pad_stick,
    cmd_pad_touch,
    cmd_picture_take,
    cmd_place_goto,
    cmd_place_leave,
    cmd_place_reload,
    cmd_place_soft_reload,
    cmd_player_connect,
    cmd_player_damage,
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
    cmd_wait_course,
    cmd_wait_frames,
    cmd_wait_map,
    cmd_wait_overlay,
    cmd_wait_player,
    cmd_wait_scene,
)
from .help_text import build_help
from .schema import COMMANDS, cmd_schema
from .scripting import cmd_py, cmd_script_list, cmd_script_run


class Opts:
    def __init__(self):
        self.session = "default"
        self.session_given = False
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
        self.node = None
        self.checked = None
        self.n = None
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
        self.no_wait = False
        self.no_restore = False
        self.inplace = False
        self.profile = None
        self.profile_id = None
        self.phase = None
        self.skip_land = False
        self.payload = None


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
            opts.session_given = True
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
    if noun in ("-h", "--help", "help"):
        opts.command = "help"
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
    meta = COMMANDS.get(opts.command, {})
    parser = argparse.ArgumentParser(
        prog=f"nsmbu-agent {noun} {verb}",
        description=meta.get("summary"),
        add_help=True,
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="Global options: -s NAME, --json, --fields a,b  "
        "(place before the command).  Full list: nsmbu-agent --help",
    )
    try:
        configure(parser, opts.command)
        parsed = parser.parse_args(args)
    except SystemExit as exc:
        if exc.code in (0, None):
            raise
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
    parser = argparse.ArgumentParser(
        prog="nsmbu-agent py",
        description=COMMANDS["py"].get("summary"),
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="Pass -s NAME.  Example: nsmbu-agent py -s play FILE",
    )
    parser.add_argument("-s", "--session", dest="py_session")
    parser.add_argument("-c", dest="code")
    parser.add_argument("file", nargs="?")
    parser.add_argument("args", nargs=argparse.REMAINDER)
    try:
        parsed = parser.parse_args(args)
    except SystemExit as exc:
        if exc.code in (0, None):
            raise
        raise CliError(
            "usage: py -s NAME -c CODE | py -s NAME FILE | py -s NAME -",
            code="USAGE",
            exit_code=EXIT_USAGE,
        ) from exc
    if parsed.py_session:
        if opts.session_given and opts.session != parsed.py_session:
            raise CliError(
                "py -s NAME does not match the earlier -s NAME",
                code="USAGE",
                exit_code=EXIT_USAGE,
                suggested_action="Pass one session name.",
            )
        opts.session = parsed.py_session
        opts.session_given = True
    opts.code = parsed.code
    opts.file = parsed.file
    extra = list(parsed.args or [])
    if extra and extra[0] == "--":
        extra = extra[1:]
    opts.args = extra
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
    elif command == "pad.touch":
        parser.add_argument("x", type=float)
        parser.add_argument("y", type=float)
        parser.add_argument("--frames", type=int, default=20)
    elif command == "wait.scene":
        parser.add_argument("scene")
        parser.add_argument("--pack")
        parser.add_argument("--timeout", type=float, default=180)
    elif command == "wait.course":
        parser.add_argument("--pack")
        parser.add_argument("--timeout", type=float, default=180)
    elif command == "wait.map":
        parser.add_argument("--node")
        parser.add_argument("--timeout", type=float, default=180)
    elif command == "wait.player":
        parser.add_argument("--timeout", type=float, default=30)
    elif command == "wait.frames":
        parser.add_argument("n", type=int)
        parser.add_argument("--timeout", type=float, default=30)
    elif command == "wait.overlay":
        parser.add_argument("name", nargs="?")
        parser.add_argument("--checked", type=int, choices=(0, 1))
        parser.add_argument("--timeout", type=float, default=10)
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
    elif command == "place.reload":
        parser.add_argument("--pack")
        parser.add_argument("--area", type=int)
        parser.add_argument("--entrance", type=int)
        parser.add_argument("--timeout", type=float, default=180)
        parser.add_argument("--no-wait", action="store_true")
    elif command == "place.soft-reload":
        parser.add_argument("--pack")
        parser.add_argument("--area", type=int)
        parser.add_argument("--entrance", type=int)
        parser.add_argument("--timeout", type=float, default=180)
        parser.add_argument("--inplace", action="store_true")
        parser.add_argument("--no-restore", action="store_true")
    elif command == "player.teleport":
        parser.add_argument("x", type=float)
        parser.add_argument("y", type=float)
        parser.add_argument("z", type=float, nargs="?")
    elif command == "player.damage":
        parser.add_argument("profile", type=int)
    elif command == "boss.demo":
        parser.add_argument("--phase", type=int)
        parser.add_argument("--skip-land", action="store_true")
    elif command == "actors.profile":
        parser.add_argument("profile_id", type=int)
    elif command == "exchange.send":
        parser.add_argument("payload")
    elif command == "player.connect":
        parser.add_argument("slot_player", type=int)
        parser.add_argument("--join", action="store_true")
    elif command == "player.disconnect":
        parser.add_argument("slot_player", type=int)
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
        "debug.dump",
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
    "wait.course": cmd_wait_course,
    "wait.map": cmd_wait_map,
    "wait.player": cmd_wait_player,
    "wait.frames": cmd_wait_frames,
    "wait.overlay": cmd_wait_overlay,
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
    "player.damage": cmd_player_damage,
    "pad.touch": cmd_pad_touch,
    "debug.dump": cmd_debug_dump,
    "place.reload": cmd_place_reload,
    "place.soft-reload": cmd_place_soft_reload,
    "boss.demo": cmd_boss_demo,
    "actors.profile": cmd_actors_profile,
    "exchange.send": cmd_exchange_send,
    "script.list": cmd_script_list,
    "script.run": cmd_script_run,
    "py": cmd_py,
    "schema": cmd_schema,
}


def dispatch(opts):
    if opts.command == "help":
        print(build_help())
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
