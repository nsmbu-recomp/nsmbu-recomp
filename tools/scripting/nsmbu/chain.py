"""Chainable handle for module-level live calls on the current session."""


class Game:
    """The current live game. Action calls return this handle so scripts can chain."""

    def __init__(self, session):
        self._session = session
        self._status_line = None

    @property
    def name(self):
        return self._session.name

    def __str__(self):
        if self._status_line:
            return self._status_line
        return f"session={self._session.name}"

    def __repr__(self):
        return self.__str__()

    def _remember(self, sample):
        if sample is not None:
            self._status_line = str(sample)
        return self

    def open(self, *launch, area=None, entrance=None):
        return self._remember(self._session.open(*launch, area=area, entrance=entrance))

    def close(self):
        self._session.close()
        self._status_line = "closed"
        return self

    def press(self, button, frames=20):
        self._session.press(button, frames=frames)
        return self

    def stick(self, x, y, frames=20):
        self._session.stick(x, y, frames=frames)
        return self

    def rstick(self, x, y, frames=20):
        self._session.rstick(x, y, frames=frames)
        return self

    def leave(self):
        self._session.leave()
        return self

    def goto(self, place, area=None, entrance=None):
        self._session.goto(place, area=area, entrance=entrance)
        return self

    def reload_pack(self, pack=None, area=None, entrance=None, wait=True, timeout=180):
        return self._remember(
            self._session.reload_pack(
                pack=pack, area=area, entrance=entrance, wait=wait, timeout=timeout
            )
        )

    def soft_reload(
        self,
        pack=None,
        area=None,
        entrance=None,
        restore_pose=True,
        timeout=180,
        inplace=False,
    ):
        return self._remember(
            self._session.soft_reload(
                pack=pack,
                area=area,
                entrance=entrance,
                restore_pose=restore_pose,
                timeout=timeout,
                inplace=inplace,
            )
        )

    def teleport(self, x, y, z=None, player=0):
        self._session.teleport(x, y, z=z, player=player)
        return self

    def overlay_open(self, tab=None):
        self._session.overlay_open(tab=tab)
        return self

    def overlay_close(self):
        self._session.overlay_close()
        return self

    def overlay_click(self, name=None, x=None, y=None, timeout=5):
        self._session.overlay_click(name=name, x=x, y=y, timeout=timeout)
        return self

    def setting(self, key, value):
        self._session.setting(key, value)
        return self

    def settings(self, **values):
        self._session.settings(**values)
        return self

    def force_damage(self, profile):
        self._session.force_damage(profile)
        return self

    def fail_when(self, pred, message="failed"):
        self._session.fail_when(pred, message)
        return self

    def clear_fails(self):
        self._session.clear_fails()
        return self

    _OMIT = object()

    def watch(self, quiet=_OMIT, stall=_OMIT):
        from .wait import UNSET

        kwargs = {}
        if quiet is not Game._OMIT:
            kwargs["quiet"] = quiet
        if stall is not Game._OMIT:
            kwargs["stall"] = stall
        if "quiet" not in kwargs:
            kwargs["quiet"] = UNSET
        if "stall" not in kwargs:
            kwargs["stall"] = UNSET
        self._session.watch(**kwargs)
        return self

    def status(self):
        return self._session.status()

    def debug_dump(self):
        return self._session.debug_dump()

    def screenshot(self, path=None):
        return self._session.screenshot(path=path)

    def log(self, tag=None, lines=40):
        return self._session.log(tag=tag, lines=lines)

    def ui(self):
        return self._session.ui()

    def overlay(self):
        return self._session.overlay()

    def actors(self, limit=None, radius=None):
        return self._session.actors(limit=limit, radius=radius)

    def boss_demo(self, phase=None, skip_land=False):
        return self._session.boss_demo(phase=phase, skip_land=skip_land)

    def picture(self, *paths_):
        return self._session.picture(*paths_)

    def exchange(self, payload):
        return self._session.exchange(payload)

    def wait(self, ready, **kwargs):
        return self._session.wait(ready, **kwargs)

    def check(self, ready, message="goal not met", read=None):
        return self._session.check(ready, message=message, read=read)

    def pulse(self, sample=None, **kwargs):
        return self._session.pulse(sample, **kwargs)
