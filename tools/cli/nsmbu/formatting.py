"""Turn a reply from the listener into the objects and text a script prints."""


def _num(value):
    if isinstance(value, float) and value.is_integer():
        return str(int(value))
    return str(value)


def status_line(reply):
    line = f"frame={_num(reply.get('frame', 0))} step={_num(reply.get('step', 0))}"
    if reply.get("scene"):
        line += f" scene={reply['scene']}"
    for key in ("course", "map"):
        if key in reply:
            line += f" {key}={1 if reply[key] else 0}"
    if reply.get("pack"):
        line += f" pack={reply['pack']}"
    if reply.get("entering"):
        line += f" entering={reply['entering']}"
    player = reply.get("player")
    if isinstance(player, dict):
        line += f" player=({player.get('x')}, {player.get('y')}, {player.get('z')})"
    else:
        line += " player=none"
    return line


class Status:
    """One status reply. print(status()) uses the status line."""

    def __init__(self, reply):
        self.frame = reply.get("frame", 0)
        self.step = reply.get("step", 0)
        self.scene = reply.get("scene") or ""
        self.course = bool(reply.get("course"))
        self.map = bool(reply.get("map"))
        self.pack = reply.get("pack") or ""
        self.entering = reply.get("entering") or ""
        player = reply.get("player")
        self.player = player if isinstance(player, dict) else None
        self.area = bool(reply.get("area"))
        self.area_no = reply.get("area_no")
        self.course_file = reply.get("course_file") or ""
        self.entrance = reply.get("entrance")
        self.file = reply.get("file")
        self.cp = reply.get("cp")
        self.node = reply.get("node")
        self.world = reply.get("world")
        self.node_name = reply.get("node_name") or ""
        self.node_x = reply.get("node_x")
        self.node_y = reply.get("node_y")
        self.map_x = reply.get("map_x")
        self.map_y = reply.get("map_y")
        self.map_lock = reply.get("map_lock")
        self.map_title = reply.get("map_title")
        self.map_players = reply.get("map_players")
        self.banner = reply.get("banner") or ""
        self._line = status_line(reply)

    def __str__(self):
        return self._line

    def __repr__(self):
        return self._line


class Overlay:
    """One settings overlay reply: open state, tab id, and clickable controls."""

    def __init__(self, reply):
        self.open = bool(reply.get("overlay"))
        self.tab = reply.get("tab") or ""
        self.items = list(reply.get("items") or [])

    def names(self):
        return [item.get("name", "") for item in self.items]

    def find(self, name):
        for item in self.items:
            if item.get("name") == name or item.get("id") == name:
                return item
        return None

    def __str__(self):
        lines = [f"overlay={1 if self.open else 0} tab={self.tab or '-'} items={len(self.items)}"]
        for item in self.items:
            checked = item.get("checked")
            mark = "" if checked is None else f" [{'x' if checked else ' '}]"
            lines.append(
                "{name}{mark} | {x0:.3f},{y0:.3f} - {x1:.3f},{y1:.3f}".format(
                    name=item.get("name", ""),
                    mark=mark,
                    x0=float(item.get("x0", 0)),
                    y0=float(item.get("y0", 0)),
                    x1=float(item.get("x1", 0)),
                    y1=float(item.get("y1", 0)),
                )
            )
        return "\n".join(lines)

    def __repr__(self):
        return self.__str__()


def format_ui(reply):
    head = f"overlay={1 if reply.get('overlay') else 0} menu={1 if reply.get('menu') else 0}"
    if "cursor" in reply:
        head += f" cursor={_num(reply['cursor'])}"
    if reply.get("tab"):
        head += f" tab={reply['tab']}"
    lines = [head]
    for button in reply.get("buttons") or []:
        mark = "*" if button.get("selected") else " "
        lines.append(f"{mark}{_num(button.get('index', 0))} {button.get('name', '')}")
    return "\n".join(lines)


def format_actors(reply):
    head = []
    if "power" in reply:
        head.append(f"power={_num(reply['power'])}")
    if reply.get("power_name"):
        head.append(f"power_name={reply['power_name']}")
    lines = [" ".join(head)] if head else []
    for actor in reply.get("actors") or []:
        lines.append(
            "profile={profile} x={x} y={y} z={z} vx={vx} vy={vy} vz={vz}".format(
                profile=_num(actor.get("profile", 0)),
                x=actor.get("x"),
                y=actor.get("y"),
                z=actor.get("z"),
                vx=actor.get("vx"),
                vy=actor.get("vy"),
                vz=actor.get("vz"),
            )
        )
    return "\n".join(lines) if lines else "actors=0"
