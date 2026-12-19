"""A live debug game: create one with `nsmbu.session(NAME)`, then call methods on it."""
import os
import re
import sys

from . import paths
from .errors import GameError
from .wait import UNSET

_cli_session = None
_cli_parsed = False
_bound_name = None
_current_name = "default"
_sessions = {}
_SESSION_RE = re.compile(r"[A-Za-z0-9][A-Za-z0-9._-]{0,31}")
_SESSION_FLAGS = ("-s", "--session")


def _validate_name(name):
    if name is None or name == "" or name == "default":
        return "default"
    if not _SESSION_RE.fullmatch(name):
        raise GameError(f"bad session name: {name}")
    return name


def cli_session():
    """Session name from `-s`, or None when the command omitted it.

    Call `session()` first so argv is parsed.
    """
    _ensure_cli_parsed()
    return _cli_session


def reset():
    """Forget the `-s NAME` parse for tests."""
    global _cli_session, _cli_parsed, _bound_name, _current_name
    _cli_session = None
    _cli_parsed = False
    _bound_name = None
    _current_name = "default"
    _sessions.clear()


def bind(name):
    """Select the session that module-level calls use.

    The CLI calls this after it parses `-s`. A later `session()` still honors
    a locked `-s` name from argv.
    """
    global _current_name, _cli_parsed, _bound_name
    _ensure_cli_parsed()
    chosen = _cli_session if _cli_session is not None else _validate_name(name)
    _current_name = chosen
    _bound_name = chosen
    _cli_parsed = True
    return current()


def current():
    """Return the Session that module-level calls use."""
    _ensure_cli_parsed()
    name = _cli_session if _cli_session is not None else _current_name
    return _cached(name)


def _cached(name):
    name = _validate_name(name)
    session = _sessions.get(name)
    if session is None:
        session = Session(name)
        _sessions[name] = session
    return session


def _owns_session_flag(argv0):
    """True for a tools/scripting script, including a subfolder such as repro/."""
    main = os.path.abspath(argv0)
    scripts = os.path.abspath(paths.SCRIPTS_DIR)
    if main != scripts and not main.startswith(scripts + os.sep):
        return False
    rel = os.path.relpath(main, scripts)
    parts = rel.split(os.sep)
    if parts[0] in ("nsmbu", "replays", "tests"):
        return False
    name = os.path.basename(main)
    if (
        name in ("__init__.py", "__main__.py")
        or name.startswith("test_")
        or name.startswith("_")
        or not name.endswith(".py")
    ):
        return False
    return True


def _take_session_args(argv):
    """Remove `-s NAME` from argv. When present, lock that name for `session()`."""
    global _cli_session, _cli_parsed, _current_name
    out = []
    chosen = None
    i = 0
    while i < len(argv):
        arg = argv[i]
        if arg in _SESSION_FLAGS:
            if chosen is not None:
                raise SystemExit("-s given twice")
            if i + 1 >= len(argv) or str(argv[i + 1]).startswith("-"):
                raise SystemExit("usage: -s NAME")
            chosen = argv[i + 1]
            i += 2
            continue
        out.append(arg)
        i += 1
    if chosen is not None:
        try:
            chosen = _validate_name(chosen)
        except GameError as exc:
            raise SystemExit(str(exc)) from exc
        _cli_session = chosen
        _cli_parsed = True
        _current_name = chosen
    return out


def _ensure_cli_parsed():
    """Parse `-s` from sys.argv once when this process is a tools/scripting script."""
    global _cli_parsed
    if _cli_parsed:
        return
    _cli_parsed = True
    if sys.argv and _owns_session_flag(sys.argv[0]):
        sys.argv[:] = _take_session_args(sys.argv)


class Session:
    """One live debug game. Create with `nsmbu.session(NAME)`."""

    def __init__(self, name="default"):
        self.name = _validate_name(name)
        self._pulse_watch = None
        self._fails = []
        self._watch_quiet = UNSET
        self._watch_stall = UNSET

    def url_path(self):
        if self.name == "default":
            return paths._temp("scripting.url")
        return paths._temp(f"scripting-{self.name}.url")

    def user_dir(self):
        """Save and log directory for a named session. Default uses the normal tree."""
        if self.name == "default":
            return None
        return os.path.join(paths.ROOT, "nsmbu", "sessions", self.name)

    def save_dir(self):
        """Directory passed as NSMBU_SAVE_DIR."""
        user = self.user_dir()
        if user:
            return os.path.join(user, "save")
        return os.path.join(paths.ROOT, "nsmbu", "sessions", "default", "save")

    def exchange(self, payload):
        from . import commands

        return commands.exchange(self, payload)

    def status(self):
        from . import commands

        return commands.status(self)

    def debug_dump(self):
        from . import commands

        return commands.debug_dump(self)

    def press(self, button, frames=20, player=1):
        from . import commands

        return commands.press(self, button, frames=frames, player=player)

    def stick(self, x, y, frames=20, player=1):
        from . import commands

        return commands.stick(self, x, y, frames=frames, player=player)

    def rstick(self, x, y, frames=20, player=1):
        from . import commands

        return commands.rstick(self, x, y, frames=frames, player=player)

    def touch(self, x, y, frames=20):
        from . import commands

        return commands.touch(self, x, y, frames=frames)

    def player_connect(self, player, join=False):
        from . import commands

        return commands.player_connect(self, player, join=join)

    def player_disconnect(self, player):
        from . import commands

        return commands.player_disconnect(self, player)

    def players(self):
        from . import commands

        return commands.players(self)

    def screenshot(self, path=None):
        from . import commands

        return commands.screenshot(self, path=path)

    def log(self, tag=None, lines=40):
        from . import commands

        return commands.log(self, tag=tag, lines=lines)

    def leave(self):
        from . import commands

        return commands.leave(self)

    def goto(self, place, area=None, entrance=None):
        from . import commands

        return commands.goto(self, place, area=area, entrance=entrance)

    def reload_pack(self, pack=None, area=None, entrance=None, wait=True, timeout=180):
        from . import commands

        return commands.reload_pack(
            self, pack=pack, area=area, entrance=entrance, wait=wait, timeout=timeout
        )

    def soft_reload(
        self,
        pack=None,
        area=None,
        entrance=None,
        restore_pose=True,
        timeout=180,
        inplace=False,
    ):
        from . import commands

        return commands.soft_reload(
            self,
            pack=pack,
            area=area,
            entrance=entrance,
            restore_pose=restore_pose,
            timeout=timeout,
            inplace=inplace,
        )

    def teleport(self, x, y, z=None, player=0):
        from . import commands

        return commands.teleport(self, x, y, z=z, player=player)

    def ui(self):
        from . import commands

        return commands.ui(self)

    def overlay(self):
        from . import commands

        return commands.overlay(self)

    def overlay_open(self, tab=None):
        from . import commands

        return commands.overlay_open(self, tab=tab)

    def overlay_close(self):
        from . import commands

        return commands.overlay_close(self)

    def overlay_click(self, name=None, x=None, y=None, timeout=5):
        from . import commands

        return commands.overlay_click(self, name=name, x=x, y=y, timeout=timeout)

    def setting(self, key, value):
        from . import commands

        return commands.setting(self, key, value)

    def settings(self, **values):
        from . import commands

        return commands.settings(self, **values)

    def actors(self, limit=None, radius=None):
        from . import commands

        return commands.actors(self, limit=limit, radius=radius)

    def force_damage(self, profile):
        from . import commands

        return commands.force_damage(self, profile)

    def boss_demo(self, phase=None, skip_land=False):
        from . import commands

        return commands.boss_demo(self, phase=phase, skip_land=skip_land)

    def picture(self, *paths_):
        from . import commands

        return commands.picture(self, *paths_)

    def open(self, *launch, area=None, entrance=None):
        from .game import open as open_game

        return open_game(self, *launch, area=area, entrance=entrance)

    def close(self):
        from .game import close as close_game

        return close_game(self)

    def fail_when(self, pred, message="failed"):
        """Raise GameError with `message` when `pred(status)` is true in wait/pulse/check."""
        self._fails.append((pred, message))
        return self

    def clear_fails(self):
        """Drop every registered fail_when pred."""
        self._fails.clear()
        return self

    def watch(self, quiet=UNSET, stall=UNSET):
        """Set default still-screen / freeze timers for later wait and pulse.

        Pass only the knobs you want to change. `quiet=5` fails when the screen
        stays still for 5 seconds. `quiet=None` disables that timer. `stall`
        is the frozen frame/step budget.
        """
        if quiet is not UNSET:
            self._watch_quiet = quiet
        if stall is not UNSET:
            self._watch_stall = stall
        return self

    def wait(self, ready, **kwargs):
        from .wait import wait as wait_fn

        return wait_fn(self, ready, **kwargs)

    def check(self, ready, message="goal not met", read=None):
        from .wait import check as check_fn

        return check_fn(self, ready, message=message, read=read)

    def pulse(self, sample=None, **kwargs):
        from .wait import pulse as pulse_fn

        return pulse_fn(self, sample, **kwargs)


def session(name="default"):
    """Return a Session for this process.

    `-s NAME` / `--session NAME` on the command wins over `name`.
    The string argument is the script default when the flag is omitted.
    The chosen name also becomes the current session for module-level calls.
    """
    global _current_name
    _ensure_cli_parsed()
    if _cli_session is not None:
        _current_name = _cli_session
        return _cached(_cli_session)
    if _bound_name is not None:
        _current_name = _bound_name
        return _cached(_bound_name)
    chosen = _validate_name(name)
    _current_name = chosen
    return _cached(chosen)
