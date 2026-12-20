"""Hot-reload a live level mod in place, then hard-reload it from Reload.

    nsmbu-agent py -s levelreload checks/level_mod_reload_inplace.py
"""
import os
import shutil
import time
from pathlib import Path

import nsmbu

ROOT = Path(__file__).resolve().parents[3]
MODIFIED = ROOT / "game" / "usa-1.0.0" / "content" / "Common" / "course_res_pack" / "1-1-modifed.szs"
USER_PACK = ROOT / "nsmbu" / "mods" / "customlevels" / "content" / "Common" / "course_res_pack" / "1-1.szs"
SHOT_DIR = Path("/tmp/nsmbu-recomp/level-mod-reload-inplace")
MODS = SHOT_DIR / "manager"
PACK = "1-1"
MOD_DIR = MODS / "mods" / "level-mod"
COPY = MOD_DIR / "content" / "Common" / "course_res_pack" / "1-1.szs"


def fail(message):
    raise nsmbu.GameError(message)


def err_log():
    return Path("/tmp/nsmbu-recomp") / f"game-open-{nsmbu.name()}.err"


def reload_lines():
    path = err_log()
    if not path.is_file():
        return []
    keys = (
        "reloaded level",
        "hard reload",
        "in-place reload failed",
        "level reload",
        "opened level",
    )
    return [line for line in path.read_text(errors="replace").splitlines() if any(k in line for k in keys)]


def stock_pack():
    for candidate in (
        ROOT / "game" / "active" / "content" / "Common" / "course_res_pack" / "1-1.szs",
        ROOT / "game" / "usa-1.3.0" / "content" / "Common" / "course_res_pack" / "1-1.szs",
    ):
        if candidate.is_file():
            return candidate
    fail("stock 1-1.szs is missing")


def write_mod(pack_bytes):
    MOD_DIR.mkdir(parents=True)
    (MOD_DIR / "content" / "Common" / "course_res_pack").mkdir(parents=True)
    COPY.write_bytes(pack_bytes)
    (MOD_DIR / "manifest.json").write_text(
        "{\n"
        '  "author": "check",\n'
        '  "content_dir": "content",\n'
        '  "format_version": 2,\n'
        '  "game_id": "nsmbu-usa",\n'
        '  "id": "level-mod",\n'
        '  "kind": "content",\n'
        '  "minimum_manager_version": "1.0.0",\n'
        '  "name": "Level mod",\n'
        '  "version": "1.0.0"\n'
        "}\n"
    )
    (MODS / "mods.json").write_text(
        "{\n"
        '  "config": {},\n'
        '  "enabled": {"level-mod": true},\n'
        '  "format_version": 1,\n'
        '  "hot_reload": false,\n'
        '  "watch_levels": {"level-mod": true}\n'
        "}\n"
    )


def stay_in_course(seconds, label):
    deadline = time.time() + seconds
    last = None
    while time.time() < deadline:
        status = nsmbu.status()
        last = status
        if status.map or not status.course or not status.area:
            nsmbu.screenshot(str(SHOT_DIR / f"fail-{label}.png"))
            fail(f"{label} left the course: {status}; log={reload_lines()}")
        time.sleep(0.05)
    return last


def wait_inplace(want, timeout=10):
    deadline = time.time() + timeout
    lines = []
    while time.time() < deadline:
        status = nsmbu.status()
        if status.map or not status.course or not status.area:
            nsmbu.screenshot(str(SHOT_DIR / "fail-reload.png"))
            fail(f"hot reload left the course: {status}; log={reload_lines()}")
        lines = reload_lines()
        inplace = [line for line in lines if "in place" in line]
        failed = [line for line in lines if "in-place reload failed" in line]
        hard = [line for line in lines if "hard reload" in line]
        if failed or hard:
            fail(f"hot reload used the map path: {lines}")
        if len(inplace) >= want:
            return lines
        time.sleep(0.05)
    fail(f"inplace reload count {len([l for l in lines if 'in place' in l])} wanted {want}: {lines}")


def wait_hard_reload(timeout=90):
    deadline = time.time() + timeout
    left = False
    lines = []
    last = None
    while time.time() < deadline:
        status = nsmbu.status()
        last = status
        if status.map or not status.course or not status.area:
            left = True
            if not (SHOT_DIR / "04-left-course.png").is_file():
                nsmbu.screenshot(str(SHOT_DIR / "04-left-course.png"))
        lines = reload_lines()
        inplace = [line for line in lines if "in place" in line]
        failed = [line for line in lines if "hard reload" in line and "reloaded level" not in line]
        hard = [line for line in lines if "hard reloaded level 1-1" in line]
        if failed:
            nsmbu.screenshot(str(SHOT_DIR / "fail-hard-reload.png"))
            fail(f"hard reload failed: {lines}")
        if hard and len(inplace) > 2:
            fail(f"Reload used the in-place path: {lines}")
        if hard and left:
            return lines
        if hard and not left:
            nsmbu.screenshot(str(SHOT_DIR / "fail-hard-stayed.png"))
            fail(f"Reload stayed in the course: {last}; log={lines}")
        time.sleep(0.05)
    nsmbu.screenshot(str(SHOT_DIR / "fail-hard-timeout.png"))
    fail(f"hard reload did not finish: left={left} last={last} log={lines}")


def standing():
    nsmbu.wait_course(pack=PACK, timeout=180)
    nsmbu.wait_frames(90)
    status = nsmbu.status()
    player = status.player or {}
    y = float(player.get("y", 0))
    if not status.course or y >= -200:
        fail(f"course not standing: {status}")
    return status


def main():
    if SHOT_DIR.exists():
        shutil.rmtree(SHOT_DIR)
    SHOT_DIR.mkdir(parents=True)
    MODS.mkdir()
    if not MODIFIED.is_file():
        fail(f"modified pack missing: {MODIFIED}")
    stock = stock_pack()
    start_bytes = USER_PACK.read_bytes() if USER_PACK.is_file() else stock.read_bytes()
    write_mod(start_bytes)

    os.environ["NSMBU_MOD_MANAGER_DIR"] = str(MODS)

    print(nsmbu.open(PACK), flush=True)
    before = standing()
    print(f"before={before}", flush=True)
    nsmbu.screenshot(str(SHOT_DIR / "01-before.png"))

    COPY.write_bytes(MODIFIED.read_bytes())
    lines = wait_inplace(1)
    print(f"watch_reload={lines}", flush=True)
    stay_in_course(1.5, "after-watch")
    after = standing()
    print(f"after_watch={after}", flush=True)
    nsmbu.screenshot(str(SHOT_DIR / "02-after-watch.png"))

    COPY.write_bytes(stock.read_bytes())
    time.sleep(0.2)
    COPY.write_bytes(MODIFIED.read_bytes())
    time.sleep(0.2)
    COPY.write_bytes(start_bytes)
    lines = wait_inplace(2, timeout=12)
    print(f"burst_reload={lines}", flush=True)
    stay_in_course(2.0, "after-burst")
    nsmbu.screenshot(str(SHOT_DIR / "03-after-burst.png"))

    nsmbu.overlay_open("mods")
    nsmbu.overlay_click("Edit mod")
    nsmbu.wait_frames(10)
    nsmbu.overlay_click("Reload##1-1")
    nsmbu.wait_frames(10)
    lines = wait_hard_reload()
    print(f"button_reload={lines}", flush=True)
    standing()
    nsmbu.screenshot(str(SHOT_DIR / "05-after-button.png"))
    nsmbu.close()
    print("ok", flush=True)


if __name__ == "__main__":
    try:
        main()
    except Exception:
        try:
            nsmbu.close()
        except Exception:
            pass
        raise
