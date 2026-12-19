"""Drive one live NSMBU debug game.

A script in tools/scripting runs with nsmbu-agent py:

    import nsmbu

    nsmbu.open("1-1")
    print(nsmbu.status())
    nsmbu.close()

Pass -s NAME on the command. --session NAME is the same flag.
The same -s on the next script uses that game.
nsmbu.name() is that bound session name.

This module exports the names below. The code is in:
errors.py      GameError
paths.py       the repo, script, save, and temp directories
sessions.py    Session and the current -s session
chain.py       chainable handle for module-level action calls
transport.py   the loopback HTTP call to the listener
formatting.py  the objects and text a script prints
commands.py    one command (used by Session methods)
wait.py        wait, check, pulse, fail helpers on a Session
play.py        reach_map, menu_quit, and fly_cheats
game.py        open() and close() for a Session
headless.py    scripted_boot() for exit-at-frame runs
"""
from .chain import Game
from .commands import BUTTONS, button_bits
from .errors import GameError
from .formatting import Overlay, Status, format_actors, format_ui, status_line
from .headless import scripted_boot
from .paths import (
    CLI_DIR,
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
from .sessions import Session, bind, cli_session, current, session
from . import game, paths, sessions, transport
from .wait import (
    UNSET,
    course_ready,
    left_course,
    left_pack,
    map_ready,
    no_player,
    standing_player,
)


def handle():
    """Return the chainable handle for the current session."""
    return Game(current())


def name():
    """Return the bound session name."""
    return current().name


def open(*launch, area=None, entrance=None):
    return handle().open(*launch, area=area, entrance=entrance)


def close():
    return handle().close()


def press(button, frames=20, player=1):
    return handle().press(button, frames=frames, player=player)


def stick(x, y, frames=20, player=1):
    return handle().stick(x, y, frames=frames, player=player)


def rstick(x, y, frames=20, player=1):
    return handle().rstick(x, y, frames=frames, player=player)


def touch(x, y, frames=20):
    return handle().touch(x, y, frames=frames)


def player_connect(player, join=False):
    return handle().player_connect(player, join=join)


def player_disconnect(player):
    return handle().player_disconnect(player)


def players():
    return handle().players()


def leave():
    return handle().leave()


def goto(place, area=None, entrance=None):
    return handle().goto(place, area=area, entrance=entrance)


def reload_pack(pack=None, area=None, entrance=None, wait=True, timeout=180):
    return handle().reload_pack(
        pack=pack, area=area, entrance=entrance, wait=wait, timeout=timeout
    )


def soft_reload(
    pack=None,
    area=None,
    entrance=None,
    restore_pose=True,
    timeout=180,
    inplace=False,
):
    return handle().soft_reload(
        pack=pack,
        area=area,
        entrance=entrance,
        restore_pose=restore_pose,
        timeout=timeout,
        inplace=inplace,
    )


def teleport(x, y, z=None, player=1):
    return handle().teleport(x, y, z=z, player=player)


def overlay_open(tab=None):
    return handle().overlay_open(tab=tab)


def overlay_close():
    return handle().overlay_close()


def overlay_click(name=None, x=None, y=None, timeout=5):
    return handle().overlay_click(name=name, x=x, y=y, timeout=timeout)


def setting(key, value):
    return handle().setting(key, value)


def settings(**values):
    return handle().settings(**values)


def boot_settings(**keys):
    return handle().boot_settings(**keys)


def clear_boot_cheats():
    return handle().clear_boot_cheats()


def fly_cheats():
    return handle().fly_cheats()


def reach_map(timeout=180):
    return current().reach_map(timeout=timeout)


def menu_quit(timeout=20):
    return current().menu_quit(timeout=timeout)


def force_damage(profile):
    return handle().force_damage(profile)


def fail_when(pred, message="failed"):
    return handle().fail_when(pred, message)


def clear_fails():
    return handle().clear_fails()


def watch(quiet=UNSET, stall=UNSET):
    return handle().watch(quiet=quiet, stall=stall)


def status():
    return current().status()


def debug_dump():
    return current().debug_dump()


def screenshot(path=None, drc=False, ahead=None, size=None, timeout=8, present=False):
    return current().screenshot(
        path=path, drc=drc, ahead=ahead, size=size, timeout=timeout, present=present
    )


def log(tag=None, lines=40):
    return current().log(tag=tag, lines=lines)


def ui():
    return current().ui()


def overlay():
    return current().overlay()


def actors(limit=None, radius=None):
    return current().actors(limit=limit, radius=radius)


def actor_rows(limit=None, radius=None):
    return current().actor_rows(limit=limit, radius=radius)


def find_profile(profile, limit=None, radius=None):
    return current().find_profile(profile, limit=limit, radius=radius)


def boss_demo(phase=None, skip_land=False):
    return current().boss_demo(phase=phase, skip_land=skip_land)


def picture(*paths_):
    return current().picture(*paths_)


def exchange(payload):
    return current().exchange(payload)


def wait(ready, **kwargs):
    return current().wait(ready, **kwargs)


def wait_scene(scene, pack=None, timeout=180, **kwargs):
    return current().wait_scene(scene, pack=pack, timeout=timeout, **kwargs)


def wait_course(pack=None, timeout=180, **kwargs):
    return current().wait_course(pack=pack, timeout=timeout, **kwargs)


def wait_player(timeout=30, **kwargs):
    return current().wait_player(timeout=timeout, **kwargs)


def wait_map(node=None, timeout=180, **kwargs):
    return current().wait_map(node=node, timeout=timeout, **kwargs)


def wait_frames(n, timeout=None, **kwargs):
    return current().wait_frames(n, timeout=timeout, **kwargs)


def wait_step(n, timeout=None, **kwargs):
    return current().wait_step(n, timeout=timeout, **kwargs)


def wait_overlay(name=None, checked=None, timeout=10, **kwargs):
    return current().wait_overlay(name=name, checked=checked, timeout=timeout, **kwargs)


def check(ready, message="goal not met", read=None):
    return current().check(ready, message=message, read=read)


def pulse(sample=None, **kwargs):
    return current().pulse(sample, **kwargs)


__all__ = [
    "BUTTONS",
    "CLI_DIR",
    "FULL_SAVE_DIR",
    "Game",
    "GameError",
    "LAUNCH",
    "Overlay",
    "PACKAGE_DIR",
    "ROOT",
    "SAVE_FILES",
    "SCRIPTS_DIR",
    "Session",
    "Status",
    "UNSET",
    "actor_rows",
    "actors",
    "bind",
    "boot_settings",
    "boss_demo",
    "button_bits",
    "check",
    "clear_boot_cheats",
    "clear_fails",
    "course_ready",
    "cli_session",
    "close",
    "current",
    "debug_dump",
    "exchange",
    "fail_when",
    "find_profile",
    "fly_cheats",
    "force_damage",
    "format_actors",
    "format_ui",
    "game",
    "goto",
    "handle",
    "install_full_save",
    "leave",
    "left_course",
    "name",
    "left_pack",
    "log",
    "map_ready",
    "menu_quit",
    "no_player",
    "open",
    "overlay",
    "overlay_click",
    "overlay_close",
    "overlay_open",
    "paths",
    "picture",
    "player_connect",
    "player_disconnect",
    "players",
    "press",
    "profile_name",
    "profile_row",
    "profile_symbol",
    "pulse",
    "reach_map",
    "reload_pack",
    "rstick",
    "save_from_launch",
    "screenshot",
    "scripted_boot",
    "session",
    "sessions",
    "setting",
    "settings",
    "soft_reload",
    "standing_player",
    "status",
    "status_line",
    "stick",
    "teleport",
    "touch",
    "transport",
    "ui",
    "wait",
    "wait_course",
    "wait_frames",
    "wait_map",
    "wait_overlay",
    "wait_player",
    "wait_scene",
    "wait_step",
    "watch",
]
