"""Edit starts Pyamoto once, then Open enters the pack like --open.

    nsmbu-agent py -s levelopen checks/level_mod_open.py
"""
import os
import shutil
import stat
import time
from pathlib import Path

import nsmbu

ROOT = Path(__file__).resolve().parents[3]
SHOT_DIR = Path("/tmp/nsmbu-recomp/level-mod-open")
MODS = SHOT_DIR / "manager"
STUB_DIR = SHOT_DIR / "bin"
EDITOR_LOG = SHOT_DIR / "editor.log"
PACK = "1-1"
OPEN_PACK = "1-2"
PICK = "1-1 Acorn Plains Way"
PICK2 = "1-2 Tilted Tunnel"
MOD_DIR = MODS / "mods" / "level-mod"
COPY = MOD_DIR / "content" / "Common" / "course_res_pack" / "1-1.szs"
COPY2 = MOD_DIR / "content" / "Common" / "course_res_pack" / "1-2.szs"


def fail(message):
    raise SystemExit(message)


def overlay_names():
    state = nsmbu.overlay()
    names = state.names()
    print(f"overlay tab={state.tab} names={names}", flush=True)
    return names


def wait_overlay_name(name, timeout=8):
    deadline = time.time() + timeout
    last = []
    while time.time() < deadline:
        last = overlay_names()
        if name in last:
            return last
        time.sleep(0.2)
    fail(f"overlay missing {name!r}: {last}")


def click_overlay(name):
    nsmbu.overlay_click(name)
    nsmbu.wait_frames(10)


def stock_pack(pack):
    for candidate in (
        ROOT / "game" / "active" / "content" / "Common" / "course_res_pack" / f"{pack}.szs",
        ROOT / "game" / "usa-1.3.0" / "content" / "Common" / "course_res_pack" / f"{pack}.szs",
    ):
        if candidate.is_file():
            return candidate
    fail(f"stock {pack}.szs is missing")


def write_stub():
    STUB_DIR.mkdir(parents=True, exist_ok=True)
    stub = STUB_DIR / "pyamoto"
    stub.write_text(
        "#!/usr/bin/env python3\n"
        "import os, sys, time\n"
        "from pathlib import Path\n"
        "log = Path(os.environ['NSMBU_LEVELMOD_EDITOR_LOG'])\n"
        "with log.open('a') as out:\n"
        "    out.write(f'{time.time():.3f} {\" \".join(sys.argv)}\\n')\n"
    )
    stub.chmod(stub.stat().st_mode | stat.S_IEXEC)
    return stub


def editor_lines():
    if not EDITOR_LOG.is_file():
        return []
    return [line for line in EDITOR_LOG.read_text().splitlines() if line.strip()]


def wait_copy(path):
    deadline = time.time() + 10
    while time.time() < deadline and not path.is_file():
        time.sleep(0.2)
    if not path.is_file():
        fail(f"copied pack missing: {path}")


def add_level(pick, copy):
    click_overlay("Add level")
    wait_overlay_name(pick)
    click_overlay(pick)
    click_overlay("Add")
    wait_copy(copy)


def main():
    if SHOT_DIR.exists():
        shutil.rmtree(SHOT_DIR)
    SHOT_DIR.mkdir(parents=True)
    MODS.mkdir()
    write_stub()
    EDITOR_LOG.write_text("")

    os.environ["NSMBU_MOD_MANAGER_DIR"] = str(MODS)
    os.environ["NSMBU_LEVELMOD_EDITOR_LOG"] = str(EDITOR_LOG)
    os.environ["PATH"] = str(STUB_DIR) + os.pathsep + os.environ.get("PATH", "")

    stock_pack(PACK)
    stock_pack(OPEN_PACK)
    print(nsmbu.open(PACK), flush=True)
    nsmbu.wait_course(pack=PACK, timeout=180)
    print(nsmbu.status(), flush=True)

    nsmbu.overlay_open("mods")
    wait_overlay_name("New mod")
    click_overlay("New mod")
    wait_overlay_name("Create")
    click_overlay("Create")
    wait_overlay_name("Add level")
    add_level(PICK, COPY)
    add_level(PICK2, COPY2)
    wait_overlay_name("Edit")

    names = overlay_names()
    if names.count("Edit") != 2 or names.count("Open") != 2:
        fail(f"expected Edit and Open on each level: {names}")

    EDITOR_LOG.write_text("")
    click_overlay("Edit##1-1")
    deadline = time.time() + 2.5
    while time.time() < deadline:
        time.sleep(0.1)
    lines = editor_lines()
    print(f"launches={lines}", flush=True)
    if len(lines) != 1:
        fail(f"Edit started Pyamoto {len(lines)} times: {lines}")
    if "-level" not in lines[0] or str(COPY) not in lines[0]:
        fail(f"stub editor did not get -level copy: {lines[0]!r}")

    click_overlay("Open##1-2")
    nsmbu.wait_course(pack=OPEN_PACK, timeout=180)
    nsmbu.fail_when(nsmbu.left_course, "mario died")
    nsmbu.fail_when(nsmbu.left_pack(OPEN_PACK), "left 1-2")
    nsmbu.wait_frames(90)
    status = nsmbu.status()
    print(status, flush=True)
    shot = nsmbu.screenshot(str(SHOT_DIR / "after-open.png"))
    print(f"shot={shot}", flush=True)
    nsmbu.close()
    if not status.course or status.pack != OPEN_PACK:
        fail(f"Open did not enter {OPEN_PACK}: {status}")
    print("ok", flush=True)


if __name__ == "__main__":
    main()
