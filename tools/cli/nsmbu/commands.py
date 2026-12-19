"""One command to the live game. Call via Session methods."""
import os
import time

from . import paths, transport
from .errors import GameError
from .formatting import Overlay, Status, format_actors, format_ui

PNG_SIG = b"\x89PNG\r\n\x1a\n"

BUTTONS = {
    "A": 0x8000,
    "B": 0x4000,
    "X": 0x2000,
    "Y": 0x1000,
    "L": 0x0020,
    "R": 0x0010,
    "ZL": 0x0080,
    "ZR": 0x0040,
    "Plus": 0x0008,
    "Minus": 0x0004,
    "Home": 0x0002,
    "Up": 0x0200,
    "Down": 0x0100,
    "Left": 0x0800,
    "Right": 0x0400,
}


def button_bits(token):
    if isinstance(token, int) and not isinstance(token, bool):
        return token
    token = str(token)
    if token in BUTTONS:
        return BUTTONS[token]
    try:
        return int(token, 16)
    except ValueError:
        raise GameError(f"unknown button: {token}")


def exchange(session, payload):
    reply = transport.post(session, payload, transport.timeout_for(payload["cmd"]))
    if reply.get("ok") is False:
        raise GameError(reply.get("error") or "failed")
    return reply


def status(session):
    return Status(exchange(session, {"cmd": "status"}))


def debug_dump(session):
    """Write logs/debug.txt (same as pressing L) and return its path."""
    reply = exchange(session, {"cmd": "debug_dump"})
    return reply.get("path") or ""


def _player_index(player):
    """Map human player 1–4 to guest index 0–3."""
    who = int(player)
    if who < 1 or who > 4:
        raise GameError(f"bad player {player} (want 1–4)")
    return who - 1


def press(session, button, frames=20, player=1):
    payload = {"cmd": "press", "bits": button_bits(button), "player": _player_index(player)}
    if frames is not None:
        payload["frames"] = int(frames)
    exchange(session, payload)


def _hold_stick(session, cmd, x, y, frames, player=1):
    payload = {"cmd": cmd, "x": float(x), "y": float(y), "player": _player_index(player)}
    if frames is not None:
        payload["frames"] = int(frames)
    exchange(session, payload)


def stick(session, x, y, frames=20, player=1):
    _hold_stick(session, "stick", x, y, frames, player=player)


def rstick(session, x, y, frames=20, player=1):
    _hold_stick(session, "rstick", x, y, frames, player=player)


def touch(session, x, y, frames=20):
    payload = {"cmd": "touch", "x": float(x), "y": float(y)}
    if frames is not None:
        payload["frames"] = int(frames)
    exchange(session, payload)


def player_connect(session, player, join=False):
    """Attach a virtual Pro pad for human player 2–4. Optional join presses + once."""
    payload = {"cmd": "player_connect", "player": _player_index(player)}
    if join:
        payload["join"] = True
    exchange(session, payload)


def player_disconnect(session, player):
    payload = {"cmd": "player_disconnect", "player": _player_index(player)}
    exchange(session, payload)


def players(session):
    return exchange(session, {"cmd": "players"}).get("players") or []


def _ini_text(value):
    if isinstance(value, bool):
        return "1" if value else "0"
    if isinstance(value, float) and value.is_integer():
        return str(int(value))
    return str(value)


def boot_settings(session, **keys):
    """Merge keys into the session settings.ini before open.

    Boot-only keys such as resScale and drcMode must be in that file before
    launch. Live settings() cannot apply them after the game is up.
    """
    if not keys:
        raise GameError("boot_settings needs at least one key")
    path = session.settings_path()
    parent = os.path.dirname(path)
    if parent:
        os.makedirs(parent, exist_ok=True)
    wanted = {str(key): _ini_text(value) for key, value in keys.items()}
    rows = []
    if os.path.isfile(path):
        with open(path, encoding="utf-8") as handle:
            for line in handle:
                raw = line.rstrip("\n")
                if not raw or raw.lstrip().startswith("#") or "=" not in raw:
                    rows.append(("raw", raw, None))
                    continue
                key, _, value = raw.partition("=")
                rows.append(("key", key.strip(), value.strip()))
    seen = set()
    out = []
    if not rows:
        out.append("# New Super Mario Bros. U settings")
    for kind, key, value in rows:
        if kind == "key" and key in wanted:
            out.append(f"{key}={wanted[key]}")
            seen.add(key)
        elif kind == "key":
            out.append(f"{key}={value}")
        else:
            out.append(key)
    for key, value in wanted.items():
        if key not in seen:
            out.append(f"{key}={value}")
    with open(path, "w", encoding="utf-8") as handle:
        handle.write("\n".join(out) + "\n")
    return path


def clear_boot_cheats(session):
    """Write noclip=0 and superStar=0 so the next launch can spawn Mario."""
    return boot_settings(session, noclip=False, superStar=False)


def png_size(path):
    """Return (width, height) from a PNG IHDR, or None when the file is unreadable."""
    try:
        with open(path, "rb") as handle:
            header = handle.read(24)
    except OSError:
        return None
    if len(header) < 24 or header[:8] != PNG_SIG or header[12:16] != b"IHDR":
        return None
    width = int.from_bytes(header[16:20], "big")
    height = int.from_bytes(header[20:24], "big")
    if width <= 0 or height <= 0:
        return None
    return width, height


def wait_png(path, size=None, timeout=8):
    """Wait until path is a readable PNG, optionally matching size (width, height)."""
    want = None if size is None else (int(size[0]), int(size[1]))
    deadline = time.time() + float(timeout)
    last = None
    while True:
        found = png_size(path)
        if found is not None and (want is None or found == want):
            return found
        if found is not None:
            last = f"size {found[0]}x{found[1]}"
        if time.time() >= deadline:
            detail = f" ({last})" if last else ""
            raise GameError(f"screenshot not ready: {path}{detail}")
        time.sleep(0.05)


def screenshot(session, path=None, drc=False, ahead=None, size=None, timeout=8, present=False):
    if not path:
        shot = "game-shot.png" if session.name == "default" else f"game-shot-{session.name}.png"
        path = paths._temp(shot)
    else:
        path = os.path.abspath(path)
    payload = {"cmd": "screenshot", "path": path}
    if drc:
        payload["drc"] = True
    if present:
        payload["present"] = True
    if ahead is not None:
        payload["ahead"] = int(ahead)
    reply = exchange(session, payload)
    written = reply.get("path") or path
    # Unit tests fake the reply and skip the file. Live dumps land on disk.
    if os.path.isfile(written) or size is not None:
        wait_png(written, size=size, timeout=timeout)
    return written


def log(session, tag=None, lines=40):
    payload = {"cmd": "log", "lines": int(lines)}
    if tag:
        payload["tag"] = tag
    reply = exchange(session, payload)
    kept = reply.get("lines") or []
    return "\n".join(str(line) for line in kept[-int(lines):])


def leave(session):
    exchange(session, {"cmd": "leave"})


def goto(session, place, area=None, entrance=None):
    """Load a place. Optional area (1-4 = courseN.bin) and entrance (NextGoto id)."""
    payload = {"cmd": "goto", "place": place}
    if area is not None:
        payload["area"] = int(area)
    if entrance is not None:
        payload["entrance"] = int(entrance)
    exchange(session, payload)


def reload_pack(session, pack=None, area=None, entrance=None, wait=True, timeout=180):
    """Leave the live course and re-enter the same pack (Phase 1 hot reload).

    Replaces the need to quit the process after editing `course_res_pack/<pack>.szs`.
    Host file opens see new bytes; course-heap teardown drops archive holders.
    When `area` / `entrance` are omitted, keeps `course_file` and `entrance` from status.
    Retries `goto` while the scene fader is still busy after leave.
    """
    import time

    from .errors import GameError
    from .formatting import Status
    from .wait import POLL, left_course

    snap = Status(exchange(session, {"cmd": "status"}))
    full = exchange(session, {"cmd": "status"})
    if pack is None:
        pack = snap.pack or full.get("pack") or ""
    pack = str(pack)
    if not pack:
        raise GameError("no pack to reload")
    if area is None and full.get("course_file"):
        area = int(full["course_file"])
    if entrance is None and "entrance" in full:
        entrance = int(full["entrance"])

    leave(session)
    session.wait(left_course, timeout=timeout)

    deadline = time.monotonic() + float(timeout)
    last_err = None
    while True:
        try:
            goto(session, pack, area=area, entrance=entrance)
            last_err = None
            break
        except GameError as exc:
            msg = str(exc)
            if not msg.startswith("scene busy"):
                raise
            last_err = exc
            if time.monotonic() >= deadline:
                raise GameError(f"reload_pack: {msg}") from exc
            time.sleep(POLL)
    if last_err is not None:
        raise GameError(f"reload_pack: {last_err}") from last_err

    if wait:
        want = pack

        def back(sample):
            return (_field_pack(sample) == want) and bool(
                sample.course if hasattr(sample, "course") else sample.get("course")
            )

        session.wait(back, timeout=timeout)
    return Status(exchange(session, {"cmd": "status"}))


def _field_pack(sample):
    if isinstance(sample, dict):
        return sample.get("pack") or ""
    return getattr(sample, "pack", None) or ""


def soft_reload(
    session,
    pack=None,
    area=None,
    entrance=None,
    restore_pose=True,
    timeout=180,
    inplace=False,
):
    """Soft reload a live course.

    Phase 2a (default): leave/re-enter like reload_pack, then teleport Mario
    back to the pre-reload pose.

    Phase 2b (`inplace=True`): keep CourseTask, host-inject courseN.bin from the
    live course_res_pack/<pack>.szs, rebuild Bg, and MapActor area-enter.
    Nested archive tree holders may stay stale; course geometry comes from the
    refreshed mpCourseArchiveRes.
    """
    import time

    from .errors import GameError
    from .formatting import Status
    from .wait import POLL

    if inplace:
        exchange(session, {"cmd": "soft_reload_inplace"})
        return Status(exchange(session, {"cmd": "status"}))

    snap = Status(exchange(session, {"cmd": "status"}))
    pose = None
    if restore_pose and snap.player:
        pose = (
            float(snap.player.get("x", 0)),
            float(snap.player.get("y", 0)),
            float(snap.player.get("z", 0)),
        )

    after = reload_pack(
        session, pack=pack, area=area, entrance=entrance, wait=True, timeout=timeout
    )
    if pose is None:
        return after

    deadline = time.monotonic() + float(timeout)
    while True:
        cur = Status(exchange(session, {"cmd": "status"}))
        if cur.player and cur.course:
            break
        if time.monotonic() >= deadline:
            raise GameError("soft_reload: no player after re-enter")
        time.sleep(POLL)

    teleport(session, pose[0], pose[1], pose[2])
    return Status(exchange(session, {"cmd": "status"}))


def teleport(session, x, y, z=None, player=1):
    """Snap the player to world coordinates. Omit z to keep the current height."""
    if z is None:
        snap = status(session)
        if not snap.player:
            raise GameError("no player")
        z = snap.player["z"]
    payload = {
        "cmd": "teleport",
        "x": float(x),
        "y": float(y),
        "z": float(z),
        "player": _player_index(player),
    }
    exchange(session, payload)


def ui(session):
    return format_ui(exchange(session, {"cmd": "ui"}))


def overlay(session):
    """Return the settings overlay state and its clickable controls."""
    return Overlay(exchange(session, {"cmd": "overlay"}))


def overlay_open(session, tab=None):
    """Open the settings overlay. A tab id such as "cheats" selects that tab."""
    payload = {"cmd": "overlay_open"}
    if tab:
        payload["tab"] = tab
    exchange(session, payload)


def overlay_close(session):
    exchange(session, {"cmd": "overlay_close"})


def overlay_click(session, name=None, x=None, y=None, timeout=5):
    """Click a control by name, or a point in the TV window given as 0..1.

    A name is resolved against the controls drawn in the last frame, so this
    retries while the overlay opens or a tab draws.
    """
    if name is not None:
        deadline = time.time() + float(timeout)
        while True:
            try:
                exchange(session, {"cmd": "overlay_click", "name": name})
                return
            except GameError as e:
                if "no overlay control" not in str(e) or time.time() >= deadline:
                    raise
            time.sleep(0.1)
    if x is None or y is None:
        raise GameError("overlay_click needs a name or x and y")
    exchange(session, {"cmd": "overlay_click", "x": float(x), "y": float(y)})


def setting(session, key, value):
    """Set one settings.ini key and apply it live. Does not open Settings.

    Keys match the session settings.ini names (noclip, cheatsEnabled,
    infiniteTime, superStar, …). Bools become "1"/"0".
    """
    exchange(session, {"cmd": "setting", "key": str(key), "value": value})


def settings(session, **values):
    """Set several settings.ini keys without opening the Settings overlay.

    Example: session.settings(cheatsEnabled=True, noclip=False, superStar=False)
    """
    if not values:
        raise GameError("settings needs at least one key")
    exchange(session, {"cmd": "settings", "values": values})


def _actors_payload(limit=None, radius=None):
    payload = {"cmd": "actors"}
    if limit is not None:
        payload["limit"] = int(limit)
    if radius is not None:
        payload["radius"] = float(radius)
    return payload


def actors(session, limit=None, radius=None):
    return format_actors(exchange(session, _actors_payload(limit, radius)))


def actor_rows(session, limit=None, radius=None):
    """Return actor probe rows as dicts. actors() still returns the printed text."""
    reply = exchange(session, _actors_payload(limit, radius))
    rows = []
    for actor in reply.get("actors") or []:
        rows.append(
            {
                "profile": int(actor.get("profile") or 0),
                "x": float(actor.get("x") or 0),
                "y": float(actor.get("y") or 0),
                "z": float(actor.get("z") or 0),
                "vx": float(actor.get("vx") or 0),
                "vy": float(actor.get("vy") or 0),
                "vz": float(actor.get("vz") or 0),
            }
        )
    return rows


def find_profile(session, profile, limit=None, radius=None):
    """Return the first actor row with that profile id, or None."""
    want = int(profile)
    for row in actor_rows(session, limit=limit, radius=radius):
        if int(row["profile"]) == want:
            return row
    return None


def force_damage(session, profile):
    """Zero Boss::mLifeHP on that profile and start the battle-end demo."""
    exchange(session, {"cmd": "force_damage", "profile": int(profile)})


def boss_demo(session, phase=None, skip_land=False):
    """Read FinalKoopaDemo BattleEd fields; pass phase= or skip_land=True."""
    payload = {"cmd": "boss_demo"}
    if skip_land:
        payload["skip_land"] = True
    elif phase is not None:
        payload["phase"] = int(phase)
    return exchange(session, payload)


def picture(session, *paths_):
    if not paths_:
        raise GameError("picture needs paths")
    reply = exchange(
        session,
        {"cmd": "picture", "paths": [os.path.abspath(path) for path in paths_]},
    )
    return "\n".join(str(path) for path in reply.get("paths") or [])
