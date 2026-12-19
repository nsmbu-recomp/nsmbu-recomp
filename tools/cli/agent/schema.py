"""Tier 2 schema metadata for nsmbu-agent commands."""
from .errors import CliError, EXIT_USAGE

COMMANDS = {
    "session.start": {
        "summary": "Start or attach to a named debug game",
        "args": ["--open PACK", "--area N", "--entrance N", "--dry-run"],
        "returns": "status object",
    },
    "session.status": {
        "summary": "Report whether this session is live",
        "args": [],
        "returns": "status object",
    },
    "session.stop": {
        "summary": "Quit this session only",
        "args": ["--dry-run"],
        "returns": "stopped flag",
    },
    "session.list": {
        "summary": "List known sessions and URLs",
        "args": [],
        "returns": "session rows",
    },
    "status.get": {
        "summary": "Full status snapshot",
        "args": ["--fields a,b"],
        "returns": "status object",
    },
    "wait.scene": {
        "summary": "Block until scene (and optional pack) match",
        "args": ["SCENE", "--pack PACK", "--timeout SEC"],
        "returns": "status object",
    },
    "wait.course": {
        "summary": "Block until the course is live and Mario is standing",
        "args": ["--pack PACK", "--timeout SEC"],
        "returns": "status object",
    },
    "wait.map": {
        "summary": "Block until the overworld reports a node name",
        "args": ["--node NODE", "--timeout SEC"],
        "returns": "status object",
    },
    "wait.player": {
        "summary": "Block until the player is standing in the course",
        "args": ["--timeout SEC"],
        "returns": "status object",
    },
    "wait.frames": {
        "summary": "Block until the TV frame counter advances by N",
        "args": ["N", "--timeout SEC"],
        "returns": "status object",
    },
    "wait.overlay": {
        "summary": "Block until the settings overlay is open",
        "args": ["[NAME]", "--checked 0|1", "--timeout SEC"],
        "returns": "overlay object",
    },
    "pad.press": {
        "summary": "Press a face or shoulder button",
        "args": ["BUTTON", "--frames N", "--player N"],
        "returns": "button, frames, player",
    },
    "pad.stick": {
        "summary": "Hold the left stick",
        "args": ["X", "Y", "--frames N", "--player N"],
        "returns": "stick values, player",
    },
    "pad.rstick": {
        "summary": "Hold the right stick",
        "args": ["X", "Y", "--frames N", "--player N"],
        "returns": "stick values, player",
    },
    "pad.touch": {
        "summary": "Touch the GamePad screen",
        "args": ["X", "Y", "--frames N"],
        "returns": "touch values",
    },
    "player.connect": {
        "summary": "Attach a virtual pad for player 2–4",
        "args": ["PLAYER", "--join"],
        "returns": "player slot",
    },
    "player.disconnect": {
        "summary": "Detach a scripting pad for player 2–4",
        "args": ["PLAYER"],
        "returns": "player slot",
    },
    "player.list": {
        "summary": "List controller slots and scripting pads",
        "args": [],
        "returns": "controller rows",
    },
    "player.teleport": {
        "summary": "Snap a player to world coordinates",
        "args": ["X", "Y", "Z"],
        "returns": "coordinates",
    },
    "player.damage": {
        "summary": "Zero a boss life value and start the battle-end demo",
        "args": ["PROFILE"],
        "returns": "profile",
    },
    "screenshot.take": {
        "summary": "Write a TV or GamePad PNG",
        "args": ["PATH"],
        "returns": "png path",
    },
    "picture.take": {
        "summary": "Write one or more render captures",
        "args": ["PATH..."],
        "returns": "png paths",
    },
    "log.get": {
        "summary": "Read recent log lines",
        "args": ["--tag TAG", "--lines N"],
        "returns": "log lines",
    },
    "actors.list": {
        "summary": "List actors near the player",
        "args": ["--limit N", "--radius N", "--fields a,b"],
        "returns": "actors",
    },
    "actors.profile": {
        "summary": "Look up an actor profile id",
        "args": ["ID"],
        "returns": "profile row",
    },
    "debug.dump": {
        "summary": "Write logs/debug.txt, same as pressing L",
        "args": [],
        "returns": "debug path",
    },
    "boss.demo": {
        "summary": "Read or set FinalKoopa BattleEd demo fields",
        "args": ["--phase N", "--skip-land"],
        "returns": "demo fields",
    },
    "exchange.send": {
        "summary": "Send one raw listener command",
        "args": ["JSON"],
        "returns": "listener reply",
    },
    "ui.get": {
        "summary": "Read focus and menu state",
        "args": [],
        "returns": "ui state",
    },
    "overlay.get": {
        "summary": "List settings overlay controls",
        "args": [],
        "returns": "overlay items",
    },
    "overlay.open": {
        "summary": "Open the settings overlay",
        "args": ["TAB"],
        "returns": "tab",
    },
    "overlay.click": {
        "summary": "Click a named overlay control",
        "args": ["NAME", "--x N", "--y N"],
        "returns": "click target",
    },
    "overlay.close": {
        "summary": "Close the settings overlay",
        "args": [],
        "returns": "open flag",
    },
    "settings.set": {
        "summary": "Write settings keys without opening the overlay",
        "args": ["KEY=VALUE..."],
        "returns": "written keys",
    },
    "place.goto": {
        "summary": "Navigate to a named place",
        "args": ["PLACE", "--area N", "--entrance N"],
        "returns": "place",
    },
    "place.leave": {
        "summary": "Leave the current course or map flow",
        "args": [],
        "returns": "left flag",
    },
    "place.reload": {
        "summary": "Leave and re-enter the current pack",
        "args": ["--pack PACK", "--area N", "--entrance N", "--timeout SEC", "--no-wait"],
        "returns": "status object",
    },
    "place.soft-reload": {
        "summary": "Reload the pack and restore the player pose",
        "args": [
            "--pack PACK",
            "--area N",
            "--entrance N",
            "--timeout SEC",
            "--inplace",
            "--no-restore",
        ],
        "returns": "status object",
    },
    "script.list": {
        "summary": "List live files under tools/scripting",
        "args": [],
        "returns": "file names",
    },
    "script.run": {
        "summary": "Run a tools/scripting file on this session",
        "args": ["FILE", "ARGS..."],
        "returns": "script stdout",
    },
    "py": {
        "summary": "Run a snippet or a tools/scripting file with nsmbu bound",
        "args": ["-s NAME", "-c CODE", "FILE", "-", "ARGS..."],
        "returns": "snippet stdout",
    },
}

HELP_SECTIONS = [
    (
        "Contract",
        [
            ("schema", "Show JSON contracts for commands"),
        ],
    ),
    (
        "Session",
        ["session.start", "session.status", "session.stop", "session.list"],
    ),
    (
        "Game",
        [
            "status.get",
            "wait.scene",
            "wait.course",
            "wait.map",
            "wait.player",
            "wait.frames",
            "wait.overlay",
            "place.goto",
            "place.leave",
            "place.reload",
            "place.soft-reload",
            "ui.get",
            "actors.list",
            "actors.profile",
            "log.get",
            "debug.dump",
            "boss.demo",
            "exchange.send",
        ],
    ),
    (
        "Input",
        [
            "pad.press",
            "pad.stick",
            "pad.rstick",
            "pad.touch",
            "player.connect",
            "player.disconnect",
            "player.list",
        ],
    ),
    (
        "Player",
        ["player.teleport", "player.damage"],
    ),
    (
        "Capture",
        ["screenshot.take", "picture.take"],
    ),
    (
        "Overlay",
        ["overlay.get", "overlay.open", "overlay.click", "overlay.close", "settings.set"],
    ),
    (
        "Scripting",
        ["script.list", "script.run", "py"],
    ),
]


def cmd_schema(opts):
    if not opts.resource:
        data = {"commands": sorted(COMMANDS)}
        return data, "\n".join(sorted(COMMANDS))
    key = opts.resource if not opts.action else f"{opts.resource}.{opts.action}"
    if key not in COMMANDS:
        raise CliError(
            f"unknown schema command: {key}",
            code="USAGE",
            exit_code=EXIT_USAGE,
            suggested_action="Run schema with no args to list command names.",
        )
    data = {"command": key, **COMMANDS[key]}
    return data, key