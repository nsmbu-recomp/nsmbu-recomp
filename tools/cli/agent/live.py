"""Live session commands that talk to the debug listener."""
import json
import os
import sys
from contextlib import contextmanager

from .errors import CliError, EXIT_NOT_FOUND, EXIT_USAGE, from_game_error
from .paths import ensure_nsmbu


def require_listener():
    if sys.platform == "win32":
        raise CliError(
            "the scripting listener is not built for Windows",
            code="UNSUPPORTED",
            suggested_action="Run live commands on Linux or macOS.",
        )


@contextmanager
def wait_output(opts):
    if not (opts.json or opts.jsonl):
        yield
        return
    old = sys.stdout
    sys.stdout = sys.stderr
    try:
        yield
    finally:
        sys.stdout = old


def bind_session(opts):
    nsmbu = ensure_nsmbu()
    try:
        nsmbu.bind(opts.session)
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    return nsmbu


def status_dict(nsmbu):
    reply = nsmbu.exchange({"cmd": "status"})
    data = dict(reply)
    data.pop("ok", None)
    data["session"] = nsmbu.current().name
    data["line"] = str(nsmbu.status())
    return data


def list_sessions(nsmbu):
    folder = nsmbu.paths._temp()
    rows = []
    try:
        names = os.listdir(folder)
    except OSError:
        names = []
    for name in sorted(names):
        session_name = nsmbu.transport._session_from_url_file(name)
        if session_name is None:
            continue
        session = nsmbu.Session(session_name)
        live = bool(nsmbu.transport.live_url(session))
        rows.append(
            {
                "session": session_name,
                "live": live,
                "url": nsmbu.transport.read_url(session),
            }
        )
    return rows


def start_plan(nsmbu, opts):
    session = nsmbu.current()
    pack = opts.open_pack
    return {
        "session": session.name,
        "attach": nsmbu.transport.listener_accepts(session),
        "open": pack,
        "area": opts.area,
        "entrance": opts.entrance,
        "save": session.save_dir(),
        "userDir": session.user_dir(),
        "muted": True,
    }


def cmd_session_start(opts):
    require_listener()
    nsmbu = bind_session(opts)
    if opts.area is not None and opts.entrance is None:
        raise CliError(
            "entrance is required when area is set",
            code="USAGE",
            exit_code=EXIT_USAGE,
            suggested_action="Pass --entrance with --area.",
        )
    plan = start_plan(nsmbu, opts)
    if opts.dry_run:
        return plan, "dry-run session start " + plan["session"]
    launch = []
    if opts.open_pack:
        launch.append(opts.open_pack)
    try:
        sample = nsmbu.current().open(
            *launch, area=opts.area, entrance=opts.entrance
        )
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    data = status_dict(nsmbu)
    data["started"] = True
    return data, str(sample)


def cmd_session_status(opts):
    require_listener()
    nsmbu = bind_session(opts)
    session = nsmbu.current()
    if not nsmbu.transport.listener_accepts(session):
        raise CliError(
            "game is not open",
            code="NOT_FOUND",
            exit_code=EXIT_NOT_FOUND,
            retryable=True,
            suggested_action="Run session start for this -s name.",
        )
    try:
        data = status_dict(nsmbu)
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    data["live"] = True
    return data, data["line"]


def cmd_session_stop(opts):
    require_listener()
    nsmbu = bind_session(opts)
    session = nsmbu.current()
    if opts.dry_run:
        return {"session": session.name, "stop": True}, "dry-run session stop"
    if not nsmbu.transport.listener_accepts(session):
        nsmbu.transport.clear_url(session)
        return {"session": session.name, "stopped": False, "already": True}, "already stopped"
    try:
        nsmbu.close()
    except nsmbu.GameError as exc:
        if "not open" in str(exc):
            nsmbu.transport.clear_url(session)
            return {"session": session.name, "stopped": False, "already": True}, "already stopped"
        raise from_game_error(exc) from exc
    return {"session": session.name, "stopped": True}, "closed"


def cmd_session_list(opts):
    require_listener()
    nsmbu = bind_session(opts)
    rows = list_sessions(nsmbu)
    lines = [
        f"{row['session']} live={1 if row['live'] else 0}"
        for row in rows
    ]
    return rows, "\n".join(lines) if lines else "sessions=0"


def cmd_status_get(opts):
    require_listener()
    nsmbu = bind_session(opts)
    try:
        data = status_dict(nsmbu)
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    return data, data["line"]


def human_player(opts, min_player=1):
    who = opts.slot_player if opts.slot_player is not None else opts.pad_player
    if who < min_player or who > 4:
        raise CliError(
            f"player must be {min_player}–4",
            code="USAGE",
            exit_code=EXIT_USAGE,
        )
    return who


def cmd_pad_press(opts):
    require_listener()
    nsmbu = bind_session(opts)
    who = human_player(opts)
    try:
        nsmbu.press(opts.button, frames=opts.frames, player=who)
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    return {"button": opts.button, "frames": opts.frames, "player": who}, f"press P{who} {opts.button}"


def cmd_pad_stick(opts, right=False):
    require_listener()
    nsmbu = bind_session(opts)
    who = human_player(opts)
    try:
        if right:
            nsmbu.rstick(opts.x, opts.y, frames=opts.frames, player=who)
        else:
            nsmbu.stick(opts.x, opts.y, frames=opts.frames, player=who)
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    kind = "rstick" if right else "stick"
    return {
        "x": opts.x,
        "y": opts.y,
        "frames": opts.frames,
        "player": who,
    }, f"{kind} P{who} {opts.x} {opts.y}"


def cmd_player_connect(opts):
    require_listener()
    nsmbu = bind_session(opts)
    who = human_player(opts, min_player=2)
    try:
        nsmbu.player_connect(who, join=opts.join)
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    return {"player": who, "join": opts.join}, f"connect P{who}"


def cmd_player_disconnect(opts):
    require_listener()
    nsmbu = bind_session(opts)
    who = human_player(opts, min_player=2)
    try:
        nsmbu.player_disconnect(who)
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    return {"player": who}, f"disconnect P{who}"


def cmd_player_list(opts):
    require_listener()
    nsmbu = bind_session(opts)
    try:
        rows = nsmbu.players()
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    return rows, f"players={len(rows)}"


def _wait_status(opts, waiter):
    require_listener()
    nsmbu = bind_session(opts)
    try:
        with wait_output(opts):
            sample = waiter(nsmbu)
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    data = status_dict(nsmbu)
    data["line"] = str(sample)
    return data, str(sample)


def cmd_wait_scene(opts):
    return _wait_status(
        opts,
        lambda nsmbu: nsmbu.wait_scene(opts.scene, pack=opts.pack, timeout=opts.timeout),
    )


def cmd_wait_course(opts):
    return _wait_status(
        opts,
        lambda nsmbu: nsmbu.wait_course(pack=opts.pack, timeout=opts.timeout),
    )


def cmd_wait_map(opts):
    return _wait_status(
        opts,
        lambda nsmbu: nsmbu.wait_map(node=opts.node, timeout=opts.timeout),
    )


def cmd_wait_player(opts):
    return _wait_status(
        opts,
        lambda nsmbu: nsmbu.wait_player(timeout=opts.timeout),
    )


def cmd_wait_frames(opts):
    return _wait_status(
        opts,
        lambda nsmbu: nsmbu.wait_frames(opts.n, timeout=opts.timeout),
    )


def cmd_wait_overlay(opts):
    require_listener()
    nsmbu = bind_session(opts)
    try:
        with wait_output(opts):
            sample = nsmbu.wait_overlay(
                name=opts.name, checked=opts.checked, timeout=opts.timeout
            )
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    overlay = getattr(sample, "overlay", sample)
    data = {
        "open": bool(getattr(overlay, "open", False)),
        "tab": getattr(overlay, "tab", "") or "",
        "items": list(getattr(overlay, "items", None) or []),
        "line": str(sample),
    }
    return data, str(sample)


def cmd_screenshot_take(opts):
    require_listener()
    nsmbu = bind_session(opts)
    try:
        path = nsmbu.screenshot(opts.path)
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    return {"path": path}, path


def cmd_picture_take(opts):
    require_listener()
    nsmbu = bind_session(opts)
    try:
        text = nsmbu.picture(*opts.paths)
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    paths = [line for line in text.splitlines() if line]
    return {"paths": paths}, text


def cmd_log_get(opts):
    require_listener()
    nsmbu = bind_session(opts)
    try:
        text = nsmbu.log(tag=opts.tag, lines=opts.lines)
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    lines = text.splitlines()
    return {"lines": lines, "text": text}, text


def cmd_actors_list(opts):
    require_listener()
    nsmbu = bind_session(opts)
    payload = {"cmd": "actors"}
    if opts.limit is not None:
        payload["limit"] = int(opts.limit)
    if opts.radius is not None:
        payload["radius"] = float(opts.radius)
    try:
        reply = nsmbu.exchange(payload)
        text = nsmbu.actors(limit=opts.limit, radius=opts.radius)
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    actors = list(reply.get("actors") or [])
    data = {
        "actors": actors,
        "power": reply.get("power"),
        "power_name": reply.get("power_name"),
        "text": text,
    }
    return data, data["text"]


def cmd_ui_get(opts):
    require_listener()
    nsmbu = bind_session(opts)
    try:
        text = nsmbu.ui()
        reply = nsmbu.exchange({"cmd": "ui"})
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    data = dict(reply)
    data.pop("ok", None)
    data["text"] = text
    return data, text


def cmd_overlay_get(opts):
    require_listener()
    nsmbu = bind_session(opts)
    try:
        overlay = nsmbu.overlay()
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    data = {"open": overlay.open, "tab": overlay.tab, "items": overlay.items}
    return data, str(overlay)


def cmd_overlay_open(opts):
    require_listener()
    nsmbu = bind_session(opts)
    try:
        nsmbu.overlay_open(opts.tab)
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    return {"tab": opts.tab, "open": True}, "overlay open"


def cmd_overlay_click(opts):
    require_listener()
    nsmbu = bind_session(opts)
    if not opts.name and (opts.x is None or opts.y is None):
        raise CliError(
            "overlay click needs a name or --x and --y",
            code="USAGE",
            exit_code=EXIT_USAGE,
            suggested_action="Pass the control name, or both --x and --y.",
        )
    try:
        nsmbu.overlay_click(name=opts.name, x=opts.x, y=opts.y)
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    return {"name": opts.name, "x": opts.x, "y": opts.y}, "overlay click"


def cmd_overlay_close(opts):
    require_listener()
    nsmbu = bind_session(opts)
    try:
        nsmbu.overlay_close()
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    return {"open": False}, "overlay close"


def _parse_value(text):
    if text in ("1", "true", "True", "yes"):
        return True
    if text in ("0", "false", "False", "no"):
        return False
    return text


def cmd_settings_set(opts):
    require_listener()
    nsmbu = bind_session(opts)
    values = {}
    for item in opts.pairs:
        if "=" not in item:
            raise CliError(
                f"settings set needs KEY=VALUE, got {item}",
                code="USAGE",
                exit_code=EXIT_USAGE,
                suggested_action="Pass pairs such as noclip=1.",
            )
        key, value = item.split("=", 1)
        values[key] = _parse_value(value)
    try:
        nsmbu.settings(**values)
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    return values, " ".join(opts.pairs)


def cmd_place_goto(opts):
    require_listener()
    nsmbu = bind_session(opts)
    try:
        nsmbu.goto(opts.place, area=opts.area, entrance=opts.entrance)
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    return {"place": opts.place, "area": opts.area, "entrance": opts.entrance}, f"goto {opts.place}"


def cmd_place_leave(opts):
    require_listener()
    nsmbu = bind_session(opts)
    try:
        nsmbu.leave()
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    return {"left": True}, "leave"


def cmd_player_teleport(opts):
    require_listener()
    nsmbu = bind_session(opts)
    try:
        nsmbu.teleport(opts.x, opts.y, opts.z)
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    return {"x": opts.x, "y": opts.y, "z": opts.z}, f"teleport {opts.x} {opts.y}"


def cmd_pad_touch(opts):
    require_listener()
    nsmbu = bind_session(opts)
    try:
        nsmbu.touch(opts.x, opts.y, frames=opts.frames)
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    return {"x": opts.x, "y": opts.y, "frames": opts.frames}, f"touch {opts.x} {opts.y}"


def cmd_debug_dump(opts):
    require_listener()
    nsmbu = bind_session(opts)
    try:
        path = nsmbu.debug_dump()
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    return {"path": path}, path or "debug dump"


def cmd_place_reload(opts):
    require_listener()
    nsmbu = bind_session(opts)
    try:
        with wait_output(opts):
            sample = nsmbu.current().reload_pack(
                pack=opts.pack,
                area=opts.area,
                entrance=opts.entrance,
                wait=not opts.no_wait,
                timeout=opts.timeout,
            )
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    data = status_dict(nsmbu)
    data["line"] = str(sample)
    return data, str(sample)


def cmd_place_soft_reload(opts):
    require_listener()
    nsmbu = bind_session(opts)
    try:
        with wait_output(opts):
            sample = nsmbu.current().soft_reload(
                pack=opts.pack,
                area=opts.area,
                entrance=opts.entrance,
                restore_pose=not opts.no_restore,
                timeout=opts.timeout,
                inplace=opts.inplace,
            )
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    data = status_dict(nsmbu)
    data["line"] = str(sample)
    data["inplace"] = opts.inplace
    return data, str(sample)


def cmd_player_damage(opts):
    require_listener()
    nsmbu = bind_session(opts)
    try:
        nsmbu.force_damage(opts.profile)
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    return {"profile": opts.profile}, f"damage {opts.profile}"


def cmd_boss_demo(opts):
    require_listener()
    nsmbu = bind_session(opts)
    try:
        reply = nsmbu.boss_demo(phase=opts.phase, skip_land=opts.skip_land)
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    data = dict(reply)
    data.pop("ok", None)
    return data, json.dumps(data, sort_keys=True)


def cmd_actors_profile(opts):
    nsmbu = ensure_nsmbu()
    row = nsmbu.profile_row(opts.profile_id)
    if row is None:
        raise CliError(
            f"unknown profile: {opts.profile_id}",
            code="NOT_FOUND",
            exit_code=EXIT_NOT_FOUND,
            suggested_action="Pass a profile id from actor_profiles.json.",
        )
    data = dict(row)
    data["name"] = nsmbu.profile_name(opts.profile_id)
    data["symbol"] = nsmbu.profile_symbol(opts.profile_id)
    name = data["name"] or data["symbol"] or str(opts.profile_id)
    return data, f"{opts.profile_id}\t{name}"


def cmd_exchange_send(opts):
    require_listener()
    nsmbu = bind_session(opts)
    try:
        payload = json.loads(opts.payload)
    except json.JSONDecodeError as exc:
        raise CliError(
            f"exchange send needs JSON: {exc}",
            code="USAGE",
            exit_code=EXIT_USAGE,
            suggested_action='Pass a JSON object such as \'{"cmd":"status"}\'.',
        ) from exc
    if not isinstance(payload, dict) or not payload.get("cmd"):
        raise CliError(
            "exchange send needs a JSON object with cmd",
            code="USAGE",
            exit_code=EXIT_USAGE,
            suggested_action='Pass a JSON object such as \'{"cmd":"status"}\'.',
        )
    try:
        reply = nsmbu.exchange(payload)
    except nsmbu.GameError as exc:
        raise from_game_error(exc) from exc
    data = dict(reply)
    return data, json.dumps(data, sort_keys=True)
