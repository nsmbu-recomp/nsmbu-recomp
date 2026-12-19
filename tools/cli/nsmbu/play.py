"""Gameplay helpers that sit on top of wait, pad, and settings calls."""
import time

from .errors import GameError
from .wait import map_ready, standing_player

_BOOT_SCENES = frozenset({"", "Boot", "Flow"})
_COURSE_SCENES = frozenset({"CourseTask"})


def _player_xy(sample):
    player = getattr(sample, "player", None)
    if not isinstance(player, dict):
        return None
    try:
        return float(player.get("x")), float(player.get("y"))
    except (TypeError, ValueError):
        return None


def _moved_far(before, after):
    if before is None or after is None:
        return False
    return abs(after[0] - before[0]) > 8 or abs(after[1] - before[1]) > 8


def _course_live(sample):
    if getattr(sample, "course", False) and getattr(sample, "area", False):
        return True
    if getattr(sample, "course", False) and standing_player(sample):
        return True
    scene = getattr(sample, "scene", "") or ""
    return scene in _COURSE_SCENES and standing_player(sample)


def reach_map(session, timeout=180):
    """Open or attach, then press A through the menus until the world map is ready.

    Returns at once when the map already has a node name.
    Raises when a course is already live.
    """
    session.open()
    sample = session.status()
    if map_ready(sample):
        return sample
    if _course_live(sample):
        raise GameError(f"course is live; leave or menu_quit first; last={sample}")
    deadline = time.monotonic() + float(timeout)
    last_press = 0.0
    while time.monotonic() < deadline:
        sample = session.status()
        session.pulse(sample)
        if map_ready(sample):
            left = max(1.0, deadline - time.monotonic())
            session.wait_map(timeout=left)
            session.wait_frames(90)
            return session.status()
        if _course_live(sample):
            raise GameError(f"course is live; leave or menu_quit first; last={sample}")
        now = time.monotonic()
        scene = sample.scene or ""
        if scene not in _BOOT_SCENES and scene != "Map" and now - last_press > 1.4:
            session.press("A", frames=12)
            last_press = now
        left = max(0.1, deadline - time.monotonic())
        session.wait_frames(18, timeout=min(30.0, left + 5.0))
    raise GameError(f"world map did not open; last={session.status()}")


def menu_quit(session, timeout=20):
    """Quit a live course from the pause menu and wait for the world map.

    Plus opens the menu once. The stick moves onto Quit. The map prompt
    starts on Cancel, so Right selects OK, then A confirms.
    """
    session.wait_frames(90)
    before = _player_xy(session.status())
    session.press("Plus", frames=10)
    session.wait_frames(90)
    if _moved_far(before, _player_xy(session.status())):
        raise GameError("plus did not open the pause menu")
    session.stick(0, -1, frames=12)
    session.wait_frames(30)
    session.press("A", frames=16)
    session.wait_frames(70)
    session.press("Right", frames=12)
    session.wait_frames(25)
    session.press("A", frames=16)
    sample = session.wait_map(timeout=timeout)
    if sample.course:
        raise GameError(f"still in course; last={sample}")
    return sample


def fly_cheats(session):
    """Turn on cheats, Noclip, and Infinite time. Leave Super Star off."""
    session.settings(
        cheatsEnabled=True,
        noclip=True,
        infiniteTime=True,
        superStar=False,
    )
