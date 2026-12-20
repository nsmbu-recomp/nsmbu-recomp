"""Open Mods on a copied 1-1 row and leave the game up for a real click.

    nsmbu-agent py -s editclick checks/level_mod_edit_ready.py
"""
import json
import os
import shutil
import stat
import time
from pathlib import Path

import nsmbu

ROOT = Path(__file__).resolve().parents[3]
SHOT_DIR = Path("/tmp/nsmbu-recomp/level-mod-editclick")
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


def wait_copy(path):
    deadline = time.time() + 10
    while time.time() < deadline and not path.is_file():
        time.sleep(0.2)
    if not path.is_file():
        fail(f"copied pack missing: {path}")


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
    nsmbu.overlay_click("Edit mod")
    nsmbu.wait_overlay("Edit mod", checked=1)
    wait_overlay_name("Edit")
    EDITOR_LOG.write_text("")
    state = nsmbu.overlay()
    items = []
    for item in state.items:
        items.append({
            "name": item.name,
            "id": item.id,
            "x0": item.x0,
            "y0": item.y0,
            "x1": item.x1,
            "y1": item.y1,
        })
    print("items=" + json.dumps(items), flush=True)
    shot = nsmbu.screenshot(str(SHOT_DIR / "ready.png"), present=True)
    print(f"shot={shot}", flush=True)
    print("ready", flush=True)


if __name__ == "__main__":
    main()
