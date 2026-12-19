"""Chainable handle for module-level live calls on the current session."""
from .wait import UNSET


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

    def press(self, button, frames=20, player=1):
        self._session.press(button, frames=frames, player=player)
        return self

    def stick(self, x, y, frames=20, player=1):
        self._session.stick(x, y, frames=frames, player=player)
        return self

    def rstick(self, x, y, frames=20, player=1):
        self._session.rstick(x, y, frames=frames, player=player)
        return self

    def touch(self, x, y, frames=20):
        self._session.touch(x, y, frames=frames)
        return self

    def player_connect(self, player, join=False):
        self._session.player_connect(player, join=join)
        return self

    def player_disconnect(self, player):
        self._session.player_disconnect(player)
        return self

    def players(self):
        return self._session.players()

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

    def teleport(self, x, y, z=None, player=1):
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

    def boot_settings(self, **keys):
        self._session.boot_settings(**keys)
        return self

    def clear_boot_cheats(self):
        self._session.clear_boot_cheats()
        return self

    def fly_cheats(self):
        self._session.fly_cheats()
        return self

    def reach_map(self, timeout=180):
        return self._remember(self._session.reach_map(timeout=timeout))

    def menu_quit(self, timeout=20):
        return self._remember(self._session.menu_quit(timeout=timeout))

    def force_damage(self, profile):
        self._session.force_damage(profile)
        return self

    def fail_when(self, pred, message="failed"):
        self._session.fail_when(pred, message)
        return self

    def clear_fails(self):
        self._session.clear_fails()
        return self

    def watch(self, quiet=UNSET, stall=UNSET):
        self._session.watch(quiet=quiet, stall=stall)
        return self

    def status(self):
        return self._session.status()

    def debug_dump(self):
        return self._session.debug_dump()

    def screenshot(self, path=None, drc=False, ahead=None, size=None, timeout=8, present=False):
        return self._session.screenshot(
            path=path, drc=drc, ahead=ahead, size=size, timeout=timeout, present=present
        )

    def log(self, tag=None, lines=40):
        return self._session.log(tag=tag, lines=lines)

    def ui(self):
        return self._session.ui()

    def overlay(self):
        return self._session.overlay()

    def actors(self, limit=None, radius=None):
        return self._session.actors(limit=limit, radius=radius)

    def actor_rows(self, limit=None, radius=None):
        return self._session.actor_rows(limit=limit, radius=radius)

    def find_profile(self, profile, limit=None, radius=None):
        return self._session.find_profile(profile, limit=limit, radius=radius)

    def boss_demo(self, phase=None, skip_land=False):
        return self._session.boss_demo(phase=phase, skip_land=skip_land)

    def picture(self, *paths_):
        return self._session.picture(*paths_)

    def exchange(self, payload):
        return self._session.exchange(payload)

    def wait(self, ready, **kwargs):
        return self._session.wait(ready, **kwargs)

    def wait_scene(self, scene, pack=None, timeout=180, **kwargs):
        return self._session.wait_scene(scene, pack=pack, timeout=timeout, **kwargs)

    def wait_course(self, pack=None, timeout=180, **kwargs):
        return self._session.wait_course(pack=pack, timeout=timeout, **kwargs)

    def wait_player(self, timeout=30, **kwargs):
        return self._session.wait_player(timeout=timeout, **kwargs)

    def wait_map(self, node=None, timeout=180, **kwargs):
        return self._session.wait_map(node=node, timeout=timeout, **kwargs)

    def wait_frames(self, n, timeout=None, **kwargs):
        return self._session.wait_frames(n, timeout=timeout, **kwargs)

    def wait_step(self, n, timeout=None, **kwargs):
        return self._session.wait_step(n, timeout=timeout, **kwargs)

    def wait_overlay(self, name=None, checked=None, timeout=10, **kwargs):
        return self._session.wait_overlay(name=name, checked=checked, timeout=timeout, **kwargs)

    def check(self, ready, message="goal not met", read=None):
        return self._session.check(ready, message=message, read=read)

    def pulse(self, sample=None, **kwargs):
        return self._session.pulse(sample, **kwargs)
