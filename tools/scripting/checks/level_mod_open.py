"""Edit starts Pyamoto once.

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
PICK = "1-1 Acorn Plains Way"
MOD_DIR = MODS / "mods" / "level-mod"
COPY = MOD_DIR / "content" / "Common" / "course_res_pack" / "1-1.szs"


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


def overlay_shot(name):
    path = SHOT_DIR / name
    written = nsmbu.screenshot(str(path), present=True)
    print(f"shot={written}", flush=True)
    return written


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
    print(nsmbu.open(PACK), flush=True)
    nsmbu.wait_course(pack=PACK, timeout=180)
    nsmbu.wait_frames(90)
    print(nsmbu.status(), flush=True)

    nsmbu.overlay_open("mods")
    wait_overlay_name("New mod")
    click_overlay("New mod")
    wait_overlay_name("Create")
    click_overlay("Create")
    wait_overlay_name("Add level")
    click_overlay("Add level")
    wait_overlay_name(PICK)
    click_overlay(PICK)
    click_overlay("Add")
    wait_copy(COPY)
    wait_overlay_name("Edit Mod Metadata")
    wait_overlay_name("Edit mod")
    click_overlay("Edit mod")
    nsmbu.wait_overlay("Edit mod", checked=1)
    wait_overlay_name("Edit")
    names = overlay_names()
    if "Edit" not in names:
        fail(f"expanded row missing Edit: {names}")
    if "Reload" not in names:
        fail(f"expanded row missing Reload: {names}")
    overlay_shot("01-edit-row.png")

    EDITOR_LOG.write_text("")
    click_overlay("Edit##1-1")
    deadline = time.time() + 3.0
    while time.time() < deadline:
        time.sleep(0.1)
    lines = editor_lines()
    print(f"launches={lines}", flush=True)
    overlay_shot("02-after-edit.png")
    if len(lines) != 1:
        fail(f"Edit started Pyamoto {len(lines)} times: {lines}")
    if "-level" not in lines[0] or str(COPY) not in lines[0]:
        fail(f"stub editor did not get -level copy: {lines[0]!r}")
    nsmbu.close()
    print("ok", flush=True)


if __name__ == "__main__":
    main()
