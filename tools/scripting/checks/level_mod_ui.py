"""Create a 1-1 level mod from the Mods tab, then reload after a copy change.

    nsmbu-agent py -s levelmod checks/level_mod_ui.py
"""
import os
import shutil
import stat
import time
from pathlib import Path

import nsmbu

ROOT = Path(__file__).resolve().parents[3]
SHOT_DIR = Path("/tmp/nsmbu-recomp/level-mod-ui")
MODS = SHOT_DIR / "manager"
STUB_DIR = SHOT_DIR / "bin"
EDITOR_LOG = SHOT_DIR / "editor.log"
PACK = "1-1"
PICK = "1-1 Acorn Plains Way"
COPY = MODS / "mods" / "level-1-1" / "content" / "Common" / "course_res_pack" / "1-1.szs"


def fail(message):
    raise nsmbu.GameError(message)


def shot(name):
    path = SHOT_DIR / name
    written = nsmbu.screenshot(str(path))
    print(f"shot={written}", flush=True)
    return written


def standing_course():
    nsmbu.wait_course(pack=PACK, timeout=180)
    nsmbu.wait_frames(90)
    status = nsmbu.status()
    player = status.player or {}
    y = float(player.get("y", 0))
    if not status.course or y >= -200:
        fail(f"course not standing: {status}")
    return status


def overlay_shot(name):
    """TV screenshots omit Settings. Present dump includes the overlay."""
    path = SHOT_DIR / name
    written = nsmbu.screenshot(str(path), present=True, timeout=15)
    print(f"overlay={written}", flush=True)
    return written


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


def stock_pack():
    for candidate in (
        ROOT / "game" / "active" / "content" / "Common" / "course_res_pack" / "1-1.szs",
        ROOT / "game" / "usa-1.3.0" / "content" / "Common" / "course_res_pack" / "1-1.szs",
    ):
        if candidate.is_file():
            return candidate
    fail("stock 1-1.szs is missing")


def write_stub():
    STUB_DIR.mkdir(parents=True, exist_ok=True)
    stub = STUB_DIR / "pyamoto"
    stub.write_text(
        "#!/usr/bin/env python3\n"
        "import os, sys\n"
        "from pathlib import Path\n"
        "Path(os.environ['NSMBU_LEVELMOD_EDITOR_LOG']).write_text(' '.join(sys.argv) + '\\n')\n"
    )
    stub.chmod(stub.stat().st_mode | stat.S_IEXEC)
    return stub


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

    stock = stock_pack()
    stock_bytes = stock.read_bytes()

    print(nsmbu.open(PACK), flush=True)
    nsmbu.wait_course(pack=PACK, timeout=180)
    print(nsmbu.status(), flush=True)

    nsmbu.overlay_open("mods")
    wait_overlay_name("New level mod")
    names = overlay_names()
    if "No mods in the mods folder." not in names and "Open mods folder" not in names:
        fail(f"Mods tab copy missing: {names}")
    nsmbu.wait_frames(15)
    overlay_shot("01-mods-empty.png")

    nsmbu.overlay_click("New level mod")
    wait_overlay_name(PICK)
    nsmbu.wait_frames(15)
    overlay_shot("02-level-picker.png")

    nsmbu.overlay_click(PICK)
    nsmbu.overlay_click("Create")

    deadline = time.time() + 10
    while time.time() < deadline and not COPY.is_file():
        time.sleep(0.2)
    if not COPY.is_file():
        fail(f"copied pack missing: {COPY}")
    if COPY.read_bytes() != stock_bytes:
        fail("copied pack does not match the dump file")
    if stock.read_bytes() != stock_bytes:
        fail("dump 1-1.szs changed")
    manifest = MODS / "mods" / "level-1-1" / "manifest.json"
    if not manifest.is_file():
        fail(f"manifest missing: {manifest}")
    text = manifest.read_text()
    for needle in ('"kind": "content"', '"format_version": 2', '"content_dir": "content"'):
        if needle not in text:
            fail(f"manifest missing {needle}: {text}")

    deadline = time.time() + 10
    editor = ""
    while time.time() < deadline:
        editor = EDITOR_LOG.read_text().strip()
        if editor:
            break
        time.sleep(0.2)
    if "-level" not in editor or str(COPY) not in editor:
        fail(f"stub editor did not get -level copy: {editor!r}")
    print(f"editor={editor}", flush=True)

    wait_overlay_name("Open in Pyamoto")
    names = overlay_names()
    if "Reload level" not in names:
        fail(f"expanded row missing Reload level: {names}")
    if "1-1  Acorn Plains Way" not in names and PICK not in names:
        fail(f"expanded row missing level name: {names}")
    nsmbu.wait_frames(15)
    overlay_shot("03-level-mod-row.png")

    nsmbu.overlay_close()
    before = standing_course()
    print(f"before={before}", flush=True)
    shot("04-course-before-edit.png")

    nsmbu.overlay_open("mods")
    wait_overlay_name("Reload level")
    with COPY.open("ab") as out:
        out.write(b"\n")
    deadline = time.time() + 20
    left = False
    while time.time() < deadline:
        status = nsmbu.status()
        if not status.course:
            left = True
            break
        time.sleep(0.2)
    if not left:
        fail("mtime watch did not leave 1-1 after the copy changed")
    print("auto-reload=ok", flush=True)
    nsmbu.overlay_close()
    standing_course()
    nsmbu.soft_reload(timeout=180)
    after = standing_course()
    print(f"after={after}", flush=True)
    shot("05-course-after-reload.png")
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
