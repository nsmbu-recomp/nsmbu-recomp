"""Tier 2 schema and Tier 3 skill text."""
import os

from .errors import CliError, EXIT_USAGE
from .paths import SKILL_PATH

COMMANDS = {
    "session.start": {
        "args": ["--open PACK", "--area N", "--entrance N", "--dry-run"],
        "returns": "status object",
    },
    "session.status": {"args": [], "returns": "status object"},
    "session.stop": {"args": ["--dry-run"], "returns": "stopped flag"},
    "session.list": {"args": [], "returns": "session rows"},
    "status.get": {"args": ["--fields a,b"], "returns": "status object"},
    "pad.press": {"args": ["BUTTON", "--frames N", "--player N"], "returns": "button, frames, player"},
    "pad.stick": {"args": ["X", "Y", "--frames N", "--player N"], "returns": "stick values, player"},
    "pad.rstick": {"args": ["X", "Y", "--frames N", "--player N"], "returns": "stick values, player"},
    "player.connect": {"args": ["PLAYER", "--join"], "returns": "player slot"},
    "player.disconnect": {"args": ["PLAYER"], "returns": "player slot"},
    "player.list": {"args": [], "returns": "controller rows"},
    "wait.scene": {"args": ["SCENE", "--pack PACK", "--timeout SEC"], "returns": "status object"},
    "screenshot.take": {"args": ["PATH"], "returns": "png path"},
    "picture.take": {"args": ["PATH..."], "returns": "png paths"},
    "log.get": {"args": ["--tag TAG", "--lines N"], "returns": "log lines"},
    "actors.list": {"args": ["--limit N", "--radius N", "--fields a,b"], "returns": "actors"},
    "ui.get": {"args": [], "returns": "ui state"},
    "overlay.get": {"args": [], "returns": "overlay items"},
    "overlay.open": {"args": ["TAB"], "returns": "tab"},
    "overlay.click": {"args": ["NAME", "--x N", "--y N"], "returns": "click target"},
    "overlay.close": {"args": [], "returns": "open flag"},
    "settings.set": {"args": ["KEY=VALUE..."], "returns": "written keys"},
    "place.goto": {"args": ["PLACE", "--area N", "--entrance N"], "returns": "place"},
    "place.leave": {"args": [], "returns": "left flag"},
    "player.teleport": {"args": ["X", "Y", "Z"], "returns": "coordinates"},
    "script.list": {"args": [], "returns": "file names"},
    "script.run": {"args": ["FILE", "ARGS..."], "returns": "script stdout"},
    "py": {"args": ["-c CODE", "FILE", "-"], "returns": "snippet stdout"},
}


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


def cmd_skills(_opts):
    if not os.path.isfile(SKILL_PATH):
        raise CliError(
            f"missing skill file: {SKILL_PATH}",
            code="ERROR",
            suggested_action="Restore .cursor/skills/nsmbu-agent/SKILL.md.",
        )
    with open(SKILL_PATH, encoding="utf-8") as fh:
        text = fh.read()
    return {"path": SKILL_PATH, "text": text}, text
