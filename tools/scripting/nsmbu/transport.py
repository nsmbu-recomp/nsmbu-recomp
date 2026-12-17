"""The loopback HTTP call to the listener in the debug game."""
import json
import os
import socket
import time
import urllib.error
import urllib.parse
import urllib.request

from . import paths
from .errors import GameError

# session.name -> (url, url_mtime_ns) after a successful ownership confirm.
_confirmed = {}


def timeout_for(cmd):
    if cmd in ("screenshot", "picture"):
        return 35
    return 15


def read_url(session):
    try:
        with open(session.url_path(), "r", encoding="utf-8") as f:
            return f.read().strip()
    except OSError:
        return ""


def clear_url(session):
    """Remove this session's URL file. Safe when the file is already gone."""
    _confirmed.pop(session.name, None)
    try:
        os.remove(session.url_path())
    except OSError:
        pass


def _endpoint(url):
    """Return host:port for a listener URL, or empty when the URL is unusable."""
    parsed = urllib.parse.urlparse(url)
    if not parsed.hostname or not parsed.port:
        return ""
    return f"{parsed.hostname}:{parsed.port}"


def _session_from_url_file(name):
    """Map scripting.url / scripting-NAME.url to a session name."""
    if name == "scripting.url":
        return "default"
    if name.startswith("scripting-") and name.endswith(".url"):
        return name[len("scripting-") : -len(".url")]
    return None


def owner_of_endpoint(endpoint):
    """Session name that most recently claimed this host:port in a URL file.

    Stale files from other sessions often still point at a live port. The newest
    claimer is usually the process that bound that port. Callers still confirm
    with the live process (status session or /proc environ) before trusting it.
    """
    if not endpoint:
        return None
    folder = paths._temp()
    try:
        names = os.listdir(folder)
    except OSError:
        return None
    best_name = None
    best_mtime = -1
    for name in names:
        session_name = _session_from_url_file(name)
        if session_name is None:
            continue
        path = os.path.join(folder, name)
        try:
            with open(path, encoding="utf-8") as f:
                claimed = _endpoint(f.read().strip())
            mtime = os.stat(path).st_mtime_ns
        except OSError:
            continue
        if claimed != endpoint:
            continue
        if mtime > best_mtime:
            best_mtime = mtime
            best_name = session_name
        elif mtime == best_mtime:
            # Same timestamp from two claimers: neither exclusively owns the port.
            best_name = None
    return best_name


def _port_open(url):
    parsed = urllib.parse.urlparse(url)
    if not parsed.hostname or not parsed.port:
        return False
    try:
        with socket.create_connection((parsed.hostname, parsed.port), 0.3):
            return True
    except OSError:
        return False


def _session_of_pid(pid):
    """Read NSMBU_SESSION from /proc/<pid>/environ. None when it cannot be read."""
    try:
        with open(f"/proc/{int(pid)}/environ", "rb") as f:
            data = f.read()
    except (OSError, TypeError, ValueError):
        return None
    for item in data.split(b"\0"):
        if item.startswith(b"NSMBU_SESSION="):
            value = item.split(b"=", 1)[1].decode("utf-8", "replace")
            return value or "default"
    return "default"


def _raw_post(url, payload, timeout):
    data = json.dumps(payload).encode()
    req = urllib.request.Request(url, data=data, headers={"Content-Type": "application/json"}, method="POST")
    try:
        with urllib.request.urlopen(req, timeout=timeout) as resp:
            return json.loads(resp.read().decode())
    except urllib.error.HTTPError as e:
        raw = e.read().decode()
        try:
            return json.loads(raw)
        except json.JSONDecodeError:
            raise GameError(raw or f"HTTP {e.code}")
    except urllib.error.URLError as e:
        raise GameError(f"game is not open: {e.reason}")


def _process_session(url, session_name):
    """Return the session name of the game at url, or None when unknown.

    A "wrong session" reply means the live process is some other session.
    """
    try:
        reply = _raw_post(url, {"cmd": "status", "session": session_name}, 2)
    except (GameError, TimeoutError, OSError, ValueError):
        return None
    if reply.get("ok") is False:
        if reply.get("error") == "wrong session":
            # Guaranteed mismatch so live_url clears the stale URL file.
            return f"!{session_name}"
        return None
    claimed = reply.get("session")
    if claimed is not None:
        return claimed
    return _session_of_pid(reply.get("pid"))


def live_url(session):
    """Return this session's listener URL only when it owns the live game.

    A stale scripting-NAME.url that still points at another session's port is
    removed so open() launches a new game instead of attaching, and close()
    does not quit the other agent. The live process (status session field, or
    NSMBU_SESSION in /proc) is the source of truth; URL mtime is fallback only.
    """
    url = read_url(session)
    if not url:
        return ""
    if not _port_open(url):
        return ""
    mtime = url_mtime(session)
    if _confirmed.get(session.name) == (url, mtime):
        return url
    claimed = _process_session(url, session.name)
    if claimed == session.name:
        _confirmed[session.name] = (url, mtime)
        return url
    if claimed is not None:
        # Live process belongs to another session.
        clear_url(session)
        return ""
    # Status probe failed. Newest URL claimer is a weak fallback only.
    if owner_of_endpoint(_endpoint(url)) == session.name:
        return url
    return ""


def post(session, payload, timeout):
    url = live_url(session)
    if not url:
        raise GameError("game is not open")
    body = dict(payload)
    body.setdefault("session", session.name)
    reply = _raw_post(url, body, timeout)
    if reply.get("ok") is False and reply.get("error") == "wrong session":
        clear_url(session)
        raise GameError("game is not open")
    return reply


def probe_reply(session):
    """Return a status reply when this session's game answers, otherwise None."""
    if not live_url(session):
        return None
    try:
        reply = post(session, {"cmd": "status"}, 2)
    except (GameError, TimeoutError, OSError):
        return None
    if reply.get("ok") is False:
        return None
    claimed = reply.get("session")
    if claimed is not None and claimed != session.name:
        clear_url(session)
        return None
    return reply


def listener_accepts(session):
    return bool(live_url(session))


def url_mtime(session):
    try:
        return os.stat(session.url_path()).st_mtime_ns
    except OSError:
        return None


def wait_reply(session, deadline, since=None):
    while time.time() < deadline:
        if since is not None and url_mtime(session) == since:
            time.sleep(0.2)
            continue
        reply = probe_reply(session)
        if reply is not None:
            return reply
        time.sleep(0.2)
    return None
