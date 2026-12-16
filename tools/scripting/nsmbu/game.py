"""Start and quit the live game."""
import os
import subprocess
import sys
import time

from . import commands, paths, sessions, transport

sys.path.insert(0, os.path.join(paths.ROOT, "tools", "lib"))
import devdata
from .errors import GameError
from .formatting import Status

# The package exports open(), so keep the builtin one for the error file here.
_open_file = open

# A launch that never logs and never listens is stuck. Stop at this silence
# instead of holding the rest of the 90 second budget.
LAUNCH_LIMIT = 90
LAUNCH_SILENCE = 45
ATTACH_LIMIT = 20


def _err_size(path):
    try:
        return os.path.getsize(path)
    except OSError:
        return 0


def open(*launch):
    """Start one muted debug game, or attach when one is already listening."""
    launch = [str(arg) for arg in launch]
    if launch and launch[0] == "--":
        launch = launch[1:]
    deadline = time.time() + LAUNCH_LIMIT
    if transport.listener_accepts():
        reply = transport.wait_reply(time.time() + ATTACH_LIMIT)
        if reply is None:
            raise GameError("game did not answer")
        if launch:
            raise GameError("game already open; use goto")
        return Status(reply)
    os.makedirs(os.path.dirname(sessions.scripting_url_path()), exist_ok=True)
    started = transport.url_mtime()
    name = sessions.session_name()
    err_name = "game-open.err" if name == "default" else f"game-open-{name}.err"
    err_path = paths._temp(err_name)
    env = os.environ.copy()
    env["NSMBU_NO_AUDIO"] = "1"
    user = sessions.session_user_dir()
    if user:
        os.makedirs(user, exist_ok=True)
        env["NSMBU_USER_DIR"] = user
        env["NSMBU_SESSION"] = name
    save_override, launch = devdata.pop_save_arg(launch)
    save = save_override or sessions.session_save_dir()
    paths.install_full_save(save)
    env["NSMBU_SAVE_DIR"] = save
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
        if transport.url_mtime() != started:
            reply = transport.probe_reply()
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


def close():
    commands.exchange({"cmd": "quit"})
    return "closed"
