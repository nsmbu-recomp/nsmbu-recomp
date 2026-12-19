"""Start and quit the live game for one Session."""
import os
import subprocess
import sys
import time

from . import paths, transport
from .errors import GameError
from .formatting import Status

# The package exports Session.open, so keep the builtin for the error file here.
_open_file = open

# A launch that never logs and never listens is stuck. Stop at this silence
# instead of holding the rest of the 90 second budget.
LAUNCH_LIMIT = 90
LAUNCH_SILENCE = 45
ATTACH_LIMIT = 20
CLOSE_LIMIT = 15


def _err_size(path):
    try:
        return os.path.getsize(path)
    except OSError:
        return 0


def _entrance_flags(area, entrance):
    """Build --area / --entrance argv for launch.py. Entrance is required."""
    flags = []
    if area is None and entrance is None:
        return flags
    if entrance is None:
        raise GameError("entrance is required when area is set")
    entrance = int(entrance)
    if entrance < 0 or entrance > 255:
        raise GameError("entrance must be 0-255")
    if area is not None:
        area = int(area)
        if area < 1 or area > 4:
            raise GameError("area must be 1-4")
        flags.extend(["--area", str(area)])
    flags.extend(["--entrance", str(entrance)])
    return flags


def open(session, *launch, area=None, entrance=None):
    """Start one muted debug game, or attach when one is already listening.

    Optional area (1-4 = courseN.bin) and entrance (NextGoto id) select where
    a directed course open starts. Example: session.open("8-43", area=3, entrance=11).
    """
    sys.path.insert(0, os.path.join(paths.ROOT, "tools", "lib"))
    import devdata

    launch = [str(arg) for arg in launch]
    if launch and launch[0] == "--":
        launch = launch[1:]
    entrance_argv = _entrance_flags(area, entrance)
    deadline = time.time() + LAUNCH_LIMIT
    if transport.listener_accepts(session):
        reply = transport.wait_reply(session, time.time() + ATTACH_LIMIT)
        if reply is None:
            raise GameError("game did not answer")
        if launch or entrance_argv:
            raise GameError("game already open; use goto")
        return Status(reply)
    os.makedirs(os.path.dirname(session.url_path()), exist_ok=True)
    started = transport.url_mtime(session)
    name = session.name
    err_name = "game-open.err" if name == "default" else f"game-open-{name}.err"
    err_path = paths._temp(err_name)
    env = os.environ.copy()
    env["NSMBU_NO_AUDIO"] = "1"
    user = session.user_dir()
    if user:
        os.makedirs(user, exist_ok=True)
        env["NSMBU_USER_DIR"] = user
        env["NSMBU_SESSION"] = name
    save_override, launch = devdata.pop_save_arg(launch)
    save = save_override or session.save_dir()
    paths.install_full_save(save)
    env["NSMBU_SAVE_DIR"] = save
    launch = [*launch, *entrance_argv]
    with _open_file(err_path, "w", encoding="utf-8") as err:
        proc = subprocess.Popen(
            [sys.executable, paths.LAUNCH, *launch],
            cwd=paths.ROOT,
            env=env,
            start_new_session=True,
            stdout=err,
            stderr=subprocess.STDOUT,
        )
    silent_since = time.time()
    last_size = _err_size(err_path)
    while time.time() < deadline:
        code = proc.poll()
        if code is not None:
            tail = ""
            try:
                with _open_file(err_path, "r", encoding="utf-8", errors="replace") as err:
                    tail = err.read()[-2000:].strip()
            except OSError:
                pass
            raise GameError(tail or f"game exited {code}")
        heard = False
        if transport.url_mtime(session) != started:
            reply = transport.probe_reply(session)
            if reply is not None:
                return Status(reply)
            heard = True
        now = time.time()
        size = _err_size(err_path)
        if size != last_size:
            last_size = size
            heard = True
        if heard:
            silent_since = now
        elif now - silent_since >= LAUNCH_SILENCE:
            raise GameError("game stalled during launch")
        time.sleep(0.2)
    raise GameError("game did not listen")


def close(session):
    from . import commands

    # transport.live_url() refuses a stale URL that points at another session,
    # so quit cannot kill a different agent's game.
    url = transport.live_url(session)
    commands.exchange(session, {"cmd": "quit"})
    deadline = time.time() + CLOSE_LIMIT
    while url and transport._port_open(url) and time.time() < deadline:
        time.sleep(0.1)
    transport.clear_url(session)
    return "closed"
