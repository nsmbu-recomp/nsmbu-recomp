"""Drive one live NSMBU debug game.

A script next to this package runs with python:

    import nsmbu
    nsmbu.open("1-1")
    print(nsmbu.status())
    nsmbu.close()

Pass -s NAME on the command. --session NAME is the same flag.
The same -s on the next script uses that game.
With no -s, nsmbu.session(NAME) in the file selects the game.

This module exports the names below. The code is in:
errors.py      GameError
paths.py       the repo, script, save, and temp directories
sessions.py    the game a script talks to, its URL file, and its save
transport.py   the loopback HTTP call to the listener
formatting.py  the objects and text a script prints
commands.py    one command, and the calls a script makes most
wait.py        wait, check, and pulse; a stuck screen fails here
game.py        open() and close()
headless.py    scripted_boot() for exit-at-frame runs
"""
from . import sessions
from .commands import (
    BUTTONS,
    actors,
    button_bits,
    debug_dump,
    exchange,
    goto,
    leave,
    log,
    overlay,
    overlay_click,
    overlay_close,
    overlay_open,
    picture,
    press,
    rstick,
    screenshot,
    setting,
    settings,
    status,
    stick,
    teleport,
    ui,
)
from .errors import GameError
from .formatting import Overlay, Status, format_actors, format_ui, status_line
from .game import close, open
from .wait import check, pulse, wait
from .headless import scripted_boot
from .profiles import profile_name, profile_row, profile_symbol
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
from .sessions import (
    cli_session,
    scripting_url_path,
    session,
    session_name,
    session_save_dir,
    session_user_dir,
)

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
    "Status",
    "actors",
    "button_bits",
    "check",
    "cli_session",
    "close",
    "debug_dump",
    "exchange",
    "format_actors",
    "format_ui",
    "goto",
    "install_full_save",
    "leave",
    "log",
    "open",
    "overlay",
    "overlay_click",
    "overlay_close",
    "overlay_open",
    "picture",
    "press",
    "profile_name",
    "profile_row",
    "profile_symbol",
    "pulse",
    "rstick",
    "save_from_launch",
    "screenshot",
    "scripted_boot",
    "scripting_url_path",
    "session",
    "session_name",
    "session_save_dir",
    "session_user_dir",
    "setting",
    "settings",
    "status",
    "status_line",
    "stick",
    "teleport",
    "ui",
    "wait",
]

# `-s NAME` on a script command selects that game before the script body runs.
sessions._install_cli_session()
