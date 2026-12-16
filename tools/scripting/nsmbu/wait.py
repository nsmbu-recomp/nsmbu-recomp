"""Stop a live wait when the game freezes or the screen stops changing.

`session.wait` polls status until the goal is true.
A frozen TV frame and guest step raise `stalled` after 20 seconds.
A screen that is not a boot or a course load raises `no progress` after 12 seconds.
`timeout` is only the backstop.
"""
import time

from .errors import GameError

STALL = 20
QUIET = 12
TIMEOUT = 90
POLL = 0.25
HEARTBEAT = 2

_LOADING_SCENES = frozenset({"", "Boot", "Flow"})
_COURSE_LOAD_SCENES = frozenset({"Map", "CourseSelect"})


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


def wait(
    session,
    ready,
    timeout=TIMEOUT,
    stall=STALL,
    quiet=QUIET,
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
    """
    clock = clock or time.monotonic
    read = read or session.status
    progress = progress or screen_key
    loading = loading or screen_loading
    watch = Watch(stall=stall, quiet=quiet)
    deadline = clock() + timeout
    last_print = None
    printed_key = None
    while True:
        sample = read()
        if ready(sample):
            print(sample, flush=True)
            return sample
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
    if not ready(sample):
        raise GameError(f"{message}; last={sample}")
    return sample


def pulse(session, sample=None, stall=STALL, clock=None, read=None, still=False):
    """Raise GameError when frame and step have not moved for `stall` seconds.

    Pass the status just read, either the status object or the raw reply dict.
    A loop with its own deadline calls this so a frozen game fails at `stall`
    instead of at that deadline. `still=True` also raises `no progress` when
    the screen stays still, with the same boot and course-load pause as `wait`.
    Let GameError leave the loop.
    """
    quiet = QUIET if still else None
    watch = session._pulse_watch
    if watch is None or watch.stall != stall or watch.quiet != quiet:
        watch = Watch(stall=stall, quiet=quiet)
        session._pulse_watch = watch
    if sample is None:
        sample = (read or session.status)()
    now = (clock or time.monotonic)()
    loading = screen_loading if still else (lambda _sample: True)
    return watch.tick(sample, now, loading=loading)
