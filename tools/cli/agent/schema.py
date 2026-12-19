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
    "script.list": {
        "summary": "List files under tools/scripting",
        "args": [],
        "returns": "file names",
    },
    "script.run": {
        "summary": "Run a tools/scripting file on this session",
        "args": ["FILE", "ARGS..."],
        "returns": "script stdout",
    },
    "py": {
        "summary": "Run a short Python snippet with nsmbu bound",
        "args": ["-c CODE", "FILE", "-"],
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
            "place.goto",
            "place.leave",
            "ui.get",
            "actors.list",
            "log.get",
        ],
    ),
    (
        "Input",
        ["pad.press", "pad.stick", "pad.rstick", "player.connect", "player.disconnect", "player.list"],
    ),
    (
        "Player",
        ["player.teleport"],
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