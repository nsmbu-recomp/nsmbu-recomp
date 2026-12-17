"""Minimal cloud69 boot for #69 shader isolation. No overlay / form change."""
import sys
import time
from pathlib import Path

import nsmbu

session = nsmbu.session("cloud69")
PACK = "1-1"
AREA = 2
ENTRANCE = 0
GOAL = (472.0, -608.0, 3000.0)
OUT = Path(nsmbu.ROOT) / ".tmp" / "game-verify" / "cloud69"


def write_boot_settings(path: Path):
    path.parent.mkdir(parents=True, exist_ok=True)
    lines = {
        "cheatsEnabled": "1",
        "infiniteTime": "1",
        "noclip": "1",
        "superStar": "0",
        "resScale": "2",
        "windowWidth": "2560",
        "windowHeight": "1440",
    }
    if path.is_file():
        for raw in path.read_text().splitlines():
            if "=" not in raw or raw.lstrip().startswith("#"):
                continue
            key, _, value = raw.partition("=")
            key = key.strip()
            if key not in lines:
                lines[key] = value.strip()
    text = "# New Super Mario Bros. U settings\n"
    for key, value in sorted(lines.items()):
        text += f"{key}={value}\n"
    path.write_text(text)


def main():
    write_boot_settings(Path(nsmbu.ROOT) / "nsmbu" / "sessions" / "cloud69" / "settings.ini")
    try:
        session.status()
    except nsmbu.GameError:
        print(session.open(PACK, area=AREA, entrance=ENTRANCE), flush=True)
    session.watch(quiet=None)
    session.wait(
        lambda s: s.pack == PACK and s.player and abs(float(s.player.get("x", 0))) > 50,
        timeout=180,
    )
    session.fail_when(nsmbu.left_pack(PACK), "left pack")
    session.settings(cheatsEnabled=True, noclip=True, infiniteTime=True, superStar=False)
    session.teleport(*GOAL)
    time.sleep(0.5)
    st = session.status()
    print("at", st, flush=True)
    OUT.mkdir(parents=True, exist_ok=True)
    path = OUT / f"probe_{int(time.time())}.png"
    shot = session.screenshot(str(path))
    print("shot", shot, flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
