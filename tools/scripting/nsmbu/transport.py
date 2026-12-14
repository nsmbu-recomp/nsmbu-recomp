"""The loopback HTTP call to the listener in the debug game."""
import json
import os
import socket
import time
import urllib.error
import urllib.parse
import urllib.request

from . import sessions
from .errors import GameError


def read_url():
    try:
        with open(sessions.scripting_url_path(), "r", encoding="utf-8") as f:
            return f.read().strip()
    except OSError:
        return ""


def timeout_for(cmd):
    if cmd in ("screenshot", "picture"):
        return 35
    return 15


def post(payload, timeout):
    url = read_url()
    if not url:
        raise GameError("game is not open")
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


def probe_reply():
    """Return a status reply when the game answers, otherwise None."""
    if not read_url():
        return None
    try:
        reply = post({"cmd": "status"}, 2)
    except (GameError, TimeoutError, OSError):
        return None
    if reply.get("ok") is False:
        return None
    return reply


def listener_accepts():
    url = read_url()
    if not url:
        return False
    parsed = urllib.parse.urlparse(url)
    if not parsed.hostname or not parsed.port:
        return False
    try:
        with socket.create_connection((parsed.hostname, parsed.port), 0.3):
            return True
    except OSError:
        return False


def url_mtime():
    try:
        return os.stat(sessions.scripting_url_path()).st_mtime_ns
    except OSError:
        return None


def wait_reply(deadline, since=None):
    while time.time() < deadline:
        if since is not None and url_mtime() == since:
            time.sleep(0.2)
            continue
        reply = probe_reply()
        if reply is not None:
            return reply
        time.sleep(0.2)
    return None
