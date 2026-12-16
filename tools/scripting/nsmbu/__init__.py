"""Drive one live NSMBU debug game.

A script next to this package runs with python:

    import nsmbu

    session = nsmbu.session("play")
    session.open("1-1")
    print(session.status())
    session.close()

Pass -s NAME on the command. --session NAME is the same flag.
The same -s on the next script uses that game.
With no -s, the name passed to nsmbu.session(NAME) selects the game.

This module exports the names below. The code is in:
errors.py      GameError
paths.py       the repo, script, save, and temp directories
sessions.py    Session and nsmbu.session()
transport.py   the loopback HTTP call to the listener
formatting.py  the objects and text a script prints
commands.py    one command (used by Session methods)
wait.py        wait, check, pulse, fail helpers on a Session
game.py        open() and close() for a Session
headless.py    scripted_boot() for exit-at-frame runs
"""
from .commands import BUTTONS, button_bits
from .errors import GameError
from .formatting import Overlay, Status, format_actors, format_ui, status_line
from .headless import scripted_boot
from .paths import (
    FULL_SAVE_DIR,
    LAUNCH,
    PACKAGE_DIR,
    ROOT,
    SAVE_FILES,
    SCRIPTS_DIR,
    install_full_save,
    save_from_launch,
)
from .profiles import profile_name, profile_row, profile_symbol
from .sessions import Session, cli_session, session
from . import sessions
from .wait import left_course, left_pack, no_player

__all__ = [
    "BUTTONS",
    "FULL_SAVE_DIR",
    "GameError",
    "LAUNCH",
    "Overlay",
    "PACKAGE_DIR",
    "ROOT",
    "SAVE_FILES",
    "SCRIPTS_DIR",
    "Session",
    "Status",
    "button_bits",
    "cli_session",
    "format_actors",
    "format_ui",
    "install_full_save",
    "left_course",
    "left_pack",
    "no_player",
    "profile_name",
    "profile_row",
    "profile_symbol",
    "save_from_launch",
    "scripted_boot",
    "session",
    "sessions",
    "status_line",
]
