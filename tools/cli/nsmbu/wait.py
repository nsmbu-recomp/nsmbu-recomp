"""Stop a live wait when the game freezes, the screen stops changing, or a fail fires.

`session.wait` polls status until the goal is true.
Named helpers `wait_scene`, `wait_course`, `wait_player`, `wait_map`,
`wait_frames`, `wait_step`, and `wait_overlay` wrap that loop for the usual goals.
A frozen TV frame and guest step raise `stalled` after 20 seconds.
A screen that is not a boot or a course load raises `no progress` after 12 seconds.
`timeout` is only the backstop.

Register script-wide fails with `session.fail_when(pred, message)`.
`wait` and `pulse` raise when any registered pred is true.
`session.watch(quiet=5)` shortens the still-screen timer for later waits.
"""
import time

from .errors import GameError

STALL = 20
QUIET = 12
TIMEOUT = 90
POLL = 0.25
HEARTBEAT = 2

# Sentinel so wait/pulse can tell "omitted" from an explicit quiet=None.
UNSET = object()

_LOADING_SCENES = frozenset({"", "Boot", "Flow"})
_COURSE_LOAD_SCENES = frozenset({"Map", "CourseSelect"})
_LEFT_SCENES = frozenset({"Map", "CourseSelect"})


def _field(sample, name, default=None):
    if isinstance(sample, dict):
        return sample.get(name, default)
    return getattr(sample, name, default)


def screen_loading(sample):
    """True while a boot or a course load is allowed to keep the same screen."""
    scene = _field(sample, "scene") or ""
    if scene in _LOADING_SCENES:
        return True
    if _field(sample, "entering"):
        return True
    if scene in _COURSE_LOAD_SCENES and _field(sample, "course"):
        return True
    return False


def screen_key(sample):
    """The fields that count as the screen moving."""
    return (
        _field(sample, "scene") or "",
        _field(sample, "pack") or "",
        _field(sample, "entering") or "",
        bool(_field(sample, "course")),
        bool(_field(sample, "map")),
    )


def left_course(sample):
    """True after death or a course quit: Map/CourseSelect with course off."""
    scene = _field(sample, "scene") or ""
    return scene in _LEFT_SCENES and not _field(sample, "course")


def no_player(sample):
    """True when the player snapshot is missing while a course is live."""
    return bool(_field(sample, "course")) and _field(sample, "player") is None


def left_pack(pack):
    """Return a fail pred that fires when status.pack is no longer `pack`."""
    want = str(pack)

    def pred(sample):
        current = _field(sample, "pack") or ""
        entering = _field(sample, "entering") or ""
        if entering == want:
            return False
        return current != want

    pred.__name__ = f"left_pack({want!r})"
    pred.__doc__ = f"True when pack is not {want!r}."
    return pred


class Watch:
    """Stall and still-screen timers for one wait."""

    def __init__(self, stall=STALL, quiet=QUIET):
        self.stall = stall
        self.quiet = quiet
        self.token = None
        self.token_at = None
        self.key = None
        self.key_at = None

    def tick(self, sample, now, progress=screen_key, loading=screen_loading):
        token = (_field(sample, "frame"), _field(sample, "step"))
        if token != self.token:
            self.token = token
            self.token_at = now
        elif self.token_at is not None and now - self.token_at >= self.stall:
            raise GameError(f"stalled; last={sample}")
        if self.quiet is None or loading(sample):
            self.key = None
            self.key_at = now
            return sample
        key = progress(sample)
        if key != self.key:
            self.key = key
            self.key_at = now
        elif self.key_at is not None and now - self.key_at >= self.quiet:
            raise GameError(f"no progress; last={sample}")
        return sample


def _session_fails(session):
    return getattr(session, "_fails", None) or ()


def _resolve(value, session_value, default):
    if value is not UNSET:
        return value
    if session_value is not UNSET:
        return session_value
    return default


def check_fails(session, sample):
    """Raise GameError when a registered fail_when pred matches."""
    for pred, message in _session_fails(session):
        if pred(sample):
            raise GameError(f"{message}; last={sample}")
    return sample


def wait(
    session,
    ready,
    timeout=TIMEOUT,
    stall=UNSET,
    quiet=UNSET,
    progress=None,
    loading=None,
    pause=time.sleep,
    clock=None,
    read=None,
):
    """Poll status until `ready(status)` is true.

    Raises GameError `stalled` when frame and step stay still for `stall` seconds.
    Raises GameError `no progress` when `progress(status)` stays still for `quiet`
    seconds. The default progress key is scene, pack, entering, course, and map.
    Boot, Flow, an empty scene, a set entering pack, and Map or CourseSelect with
    course set pause that timer. Pass `quiet=None` to keep waiting until `timeout`
    or a freeze. Pass `progress` when the goal is a map node or an actor.

    Registered `session.fail_when` preds raise before the still-screen timers.
    Omitted `stall` / `quiet` use `session.watch` values when set.
    """
    clock = clock or time.monotonic
    read = read or session.status
    progress = progress or screen_key
    loading = loading or screen_loading
    stall = _resolve(stall, getattr(session, "_watch_stall", UNSET), STALL)
    quiet = _resolve(quiet, getattr(session, "_watch_quiet", UNSET), QUIET)
    watch = Watch(stall=stall, quiet=quiet)
    deadline = clock() + timeout
    last_print = None
    printed_key = None
    while True:
        sample = read()
        if ready(sample):
            print(sample, flush=True)
            return sample
        try:
            check_fails(session, sample)
        except GameError:
            print(sample, flush=True)
            raise
        now = clock()
        if now >= deadline:
            print(sample, flush=True)
            raise GameError(f"timeout; last={sample}")
        try:
            watch.tick(sample, now, progress=progress, loading=loading)
        except GameError:
            print(sample, flush=True)
            raise
        key = progress(sample)
        if key != printed_key or last_print is None or now - last_print >= HEARTBEAT:
            print(sample, flush=True)
            printed_key = key
            last_print = now
        pause(POLL)


def check(session, ready, message="goal not met", read=None):
    """Read status once and raise GameError when `ready(status)` is false."""
    sample = (read or session.status)()
    print(sample, flush=True)
    if ready(sample):
        return sample
    check_fails(session, sample)
    raise GameError(f"{message}; last={sample}")


def pulse(session, sample=None, stall=UNSET, quiet=UNSET, clock=None, read=None, still=False):
    """Raise GameError when frame and step have not moved for `stall` seconds.

    Pass the status just read, either the status object or the raw reply dict.
    A loop with its own deadline calls this so a frozen game fails at `stall`
    instead of at that deadline. `still=True` also raises `no progress` when
    the screen stays still, with the same boot and course-load pause as `wait`.
    Registered `session.fail_when` preds raise on every pulse.
    Omitted `stall` / `quiet` use `session.watch` values when set.
    Let GameError leave the loop.
    """
    stall = _resolve(stall, getattr(session, "_watch_stall", UNSET), STALL)
    session_quiet = getattr(session, "_watch_quiet", UNSET)
    if quiet is UNSET:
        if still:
            quiet = QUIET if session_quiet is UNSET else session_quiet
        elif session_quiet is not UNSET:
            # watch(quiet=N) makes pulse fail on a still screen too.
            quiet = session_quiet
        else:
            quiet = None
    use_still = still or quiet is not None
    watch = session._pulse_watch
    if watch is None or watch.stall != stall or watch.quiet != quiet:
        watch = Watch(stall=stall, quiet=quiet)
        session._pulse_watch = watch
    if sample is None:
        sample = (read or session.status)()
    line = str(sample)
    last = getattr(session, "_pulse_status_line", None)
    if line != last:
        print(line, flush=True)
        session._pulse_status_line = line
    check_fails(session, sample)
    now = (clock or time.monotonic)()
    loading = screen_loading if use_still else (lambda _sample: True)
    return watch.tick(sample, now, loading=loading)


STANDING_X = 50
STANDING_Y = -200
_COURSE_READY_SCENES = frozenset({"CourseTask", "Map"})


def standing_player(sample):
    """True when the player snapshot is on the course floor."""
    player = _field(sample, "player")
    if not isinstance(player, dict):
        return False
    try:
        x = float(player.get("x"))
        y = float(player.get("y"))
    except (TypeError, ValueError):
        return False
    return abs(x) > STANDING_X and y < STANDING_Y


def course_ready(sample, pack=None):
    """True when the course is live and Mario is standing.

    A directed open can keep scene=Map while area and course are already set.
    """
    if pack and (_field(sample, "pack") or "") != str(pack):
        return False
    if not _field(sample, "course") or not _field(sample, "area"):
        return False
    scene = _field(sample, "scene") or ""
    if scene not in _COURSE_READY_SCENES:
        return False
    return standing_player(sample)


def map_ready(sample, node=None):
    """True when the overworld has a node name, optionally matching `node`."""
    if not _field(sample, "map"):
        return False
    name = _field(sample, "node_name") or ""
    if not name:
        return False
    if node and name != node:
        return False
    return True


def map_progress(sample):
    """Screen key plus the map node, so a settle wait can see the node appear."""
    return screen_key(sample) + (_field(sample, "node_name") or "",)


def pose_progress(sample):
    """Screen key plus whether Mario is standing."""
    return screen_key(sample) + (standing_player(sample),)


def wait_scene(session, scene, pack=None, timeout=180, **kwargs):
    """Wait until status.scene matches, and pack when given."""
    want = str(scene)
    want_pack = None if pack is None else str(pack)

    def ready(sample):
        if (_field(sample, "scene") or "") != want:
            return False
        if want_pack and (_field(sample, "pack") or "") != want_pack:
            return False
        return True

    return wait(session, ready, timeout=timeout, **kwargs)


def wait_course(session, pack=None, timeout=180, **kwargs):
    """Wait until the course is live and Mario is standing."""
    kwargs.setdefault("progress", pose_progress)
    return wait(session, lambda sample: course_ready(sample, pack=pack), timeout=timeout, **kwargs)


def wait_player(session, timeout=30, **kwargs):
    """Wait until the player snapshot is present and standing."""
    kwargs.setdefault("progress", pose_progress)
    return wait(session, standing_player, timeout=timeout, **kwargs)


def wait_map(session, node=None, timeout=180, **kwargs):
    """Wait until the overworld reports a node name."""
    kwargs.setdefault("progress", map_progress)
    return wait(session, lambda sample: map_ready(sample, node=node), timeout=timeout, **kwargs)


def wait_frames(session, n, timeout=None, **kwargs):
    """Wait until the TV frame counter advances by `n`."""
    count = int(n)
    if count < 0:
        raise GameError("wait_frames needs a non-negative count")
    read = kwargs.pop("read", None) or session.status
    start = read()
    base = int(_field(start, "frame") or 0)
    if timeout is None:
        timeout = max(30.0, count / 10.0)

    def ready(sample):
        return int(_field(sample, "frame") or 0) >= base + count

    kwargs.setdefault("progress", lambda sample: _field(sample, "frame"))
    kwargs["read"] = read
    return wait(session, ready, timeout=timeout, **kwargs)


def wait_step(session, n, timeout=None, **kwargs):
    """Wait until the guest step counter advances by `n`."""
    count = int(n)
    if count < 0:
        raise GameError("wait_step needs a non-negative count")
    read = kwargs.pop("read", None) or session.status
    start = read()
    base = int(_field(start, "step") or 0)
    if timeout is None:
        timeout = max(30.0, count / 10.0)

    def ready(sample):
        return int(_field(sample, "step") or 0) >= base + count

    kwargs.setdefault("progress", lambda sample: _field(sample, "step"))
    kwargs["read"] = read
    return wait(session, ready, timeout=timeout, **kwargs)


class OverlaySample:
    """Status timers plus the overlay snapshot for wait_overlay."""

    def __init__(self, status, overlay):
        self.status = status
        self.overlay = overlay
        self.frame = _field(status, "frame")
        self.step = _field(status, "step")
        self.scene = _field(status, "scene") or ""
        self.pack = _field(status, "pack") or ""
        self.entering = _field(status, "entering") or ""
        self.course = _field(status, "course")
        self.map = _field(status, "map")
        self.player = _field(status, "player")
        self.open = bool(getattr(overlay, "open", False))
        self.tab = getattr(overlay, "tab", "") or ""
        self.items = list(getattr(overlay, "items", None) or [])

    def find(self, name):
        finder = getattr(self.overlay, "find", None)
        if finder is not None:
            return finder(name)
        for item in self.items:
            if item.get("name") == name or item.get("id") == name:
                return item
        return None

    def __str__(self):
        return f"{self.status}\n{self.overlay}"


def overlay_progress(sample):
    return (
        bool(getattr(sample, "open", False)),
        getattr(sample, "tab", "") or "",
        tuple(
            (item.get("name"), item.get("checked"))
            for item in (getattr(sample, "items", None) or [])
        ),
    )


def wait_overlay(session, name=None, checked=None, timeout=10, **kwargs):
    """Wait until the settings overlay is open, optionally with one control."""
    want_checked = None if checked is None else int(checked)
    user_read = kwargs.pop("read", None)

    def read():
        overlay = user_read() if user_read is not None else session.overlay()
        if isinstance(overlay, OverlaySample):
            return overlay
        if getattr(overlay, "frame", None) is not None and hasattr(overlay, "open"):
            return overlay
        return OverlaySample(session.status(), overlay)

    def ready(sample):
        if not getattr(sample, "open", False):
            return False
        if name is None:
            return True
        finder = getattr(sample, "find", None)
        item = finder(name) if finder is not None else None
        if item is None:
            return False
        if want_checked is None:
            return True
        try:
            return int(item.get("checked")) == want_checked
        except (TypeError, ValueError):
            return False

    kwargs.setdefault("quiet", None)
    kwargs.setdefault("progress", overlay_progress)
    kwargs["read"] = read
    return wait(session, ready, timeout=timeout, **kwargs)
