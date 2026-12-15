"""The game a script talks to: the default session, or one named by `-s NAME`."""
import os
import re
import sys

from . import paths
from .errors import GameError

_session = "default"
_cli_session = None
_SESSION_RE = re.compile(r"[A-Za-z0-9][A-Za-z0-9._-]{0,31}")
_SESSION_FLAGS = ("-s", "--session")


def session_name():
    return _session


def cli_session():
    """Session selected by `-s`, or None when the command omitted it."""
    return _cli_session


def _assign_session(name):
    global _session
    if name is None or name == "" or name == "default":
        _session = "default"
        return _session
    if not _SESSION_RE.fullmatch(name):
        raise GameError(f"bad session name: {name}")
    _session = name
    return _session


def session(name=None):
    """Select the game this process talks to. `default` is the unnamed session.

    `-s NAME` on the command keeps that game. A later call does not change it.
    """
    if _cli_session is not None:
        return _assign_session(_cli_session)
    return _assign_session(name)


def reset():
    """Go back to the default session and forget the `-s NAME` lock."""
    global _session, _cli_session
    _session = "default"
    _cli_session = None


def _owns_session_flag(argv0):
    """True for a script next to this package, not for a test or the package itself."""
    main = os.path.abspath(argv0)
    if os.path.dirname(main) != paths.SCRIPTS_DIR:
        return False
    return os.path.basename(main) not in ("test_nsmbu.py", "__init__.py")


def _take_session_args(argv):
    """Remove `-s NAME` from argv and select that game."""
    global _cli_session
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
            _assign_session(chosen)
        except GameError as exc:
            raise SystemExit(str(exc)) from exc
        _cli_session = _session
    return out


def _install_cli_session():
    if sys.argv and _owns_session_flag(sys.argv[0]):
        sys.argv[:] = _take_session_args(sys.argv)


def scripting_url_path():
    if _session == "default":
        return paths._temp("scripting.url")
    return paths._temp(f"scripting-{_session}.url")


def session_user_dir():
    """Save and log directory for a named session. The default session uses the normal tree."""
    if _session == "default":
        return None
    return os.path.join(paths.ROOT, "nsmbu", "sessions", _session)


def session_save_dir():
    """Directory passed as NSMBU_SAVE_DIR. Named sessions keep it under their user tree."""
    user = session_user_dir()
    if user:
        return os.path.join(user, "save")
    return os.path.join(paths.ROOT, "nsmbu", "sessions", "default", "save")
