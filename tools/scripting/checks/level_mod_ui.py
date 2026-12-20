"""Create an empty level mod, add packs, then check Hot reload level on change.

    nsmbu-agent py -s levelmod checks/level_mod_ui.py
"""
import os
import shutil
import stat
import time
from pathlib import Path

import nsmbu

ROOT = Path(__file__).resolve().parents[3]
MODIFIED = ROOT / "game" / "usa-1.0.0" / "content" / "Common" / "course_res_pack" / "1-1-modifed.szs"
SHOT_DIR = Path("/tmp/nsmbu-recomp/level-mod-ui")
MODS = SHOT_DIR / "manager"
STUB_DIR = SHOT_DIR / "bin"
EDITOR_LOG = SHOT_DIR / "editor.log"
PACK = "1-1"
PICK = "1-1 Acorn Plains Way"
PICK2 = "1-2 Tilted Tunnel"
MOD_DIR = MODS / "mods" / "level-mod"
COPY = MOD_DIR / "content" / "Common" / "course_res_pack" / "1-1.szs"
COPY2 = MOD_DIR / "content" / "Common" / "course_res_pack" / "1-2.szs"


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


def overlay_ids():
    state = nsmbu.overlay()
    ids = [item.get("id", "") for item in state.items]
    print(f"overlay ids={ids}", flush=True)
    return ids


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
    """Queue one overlay click, then wait until that click finishes."""
    nsmbu.overlay_click(name)
    nsmbu.wait_frames(10)


def missing_level_buttons(names, ids=None):
    hidden = []
    if ids is None:
        ids = overlay_ids()
    for pack in ("1-1", "1-2", "1-25"):
        for prefix in ("Edit##", "Open##", "Reload##"):
            label = prefix + pack
            if label in ids:
                hidden.append(label)
    if "Hot reload level on change" in names:
        hidden.append("Hot reload level on change")
    return hidden


def reveal_edit_controls():
    wait_overlay_name("Edit mod")
    nsmbu.wait_overlay("Edit mod", checked=0)
    names = overlay_names()
    shown = missing_level_buttons(names)
    if shown:
        fail(f"level buttons visible before Edit mod: {shown}")
    click_overlay("Edit mod")
    nsmbu.wait_overlay("Edit mod", checked=1)
    wait_overlay_name("Hot reload level on change")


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
        "import os, sys\n"
        "from pathlib import Path\n"
        "Path(os.environ['NSMBU_LEVELMOD_EDITOR_LOG']).write_text(' '.join(sys.argv) + '\\n')\n"
    )
    stub.chmod(stub.stat().st_mode | stat.S_IEXEC)
    return stub


def wait_editor(copy):
    deadline = time.time() + 10
    editor = ""
    while time.time() < deadline:
        editor = EDITOR_LOG.read_text().strip()
        if "-level" in editor and str(copy) in editor:
            print(f"editor={editor}", flush=True)
            return editor
        time.sleep(0.2)
    fail(f"stub editor did not get -level copy: {editor!r}")


def err_log():
    return Path("/tmp/nsmbu-recomp") / f"game-open-{nsmbu.name()}.err"


def reload_lines():
    path = err_log()
    if not path.is_file():
        return []
    keys = ("reloaded level", "hard reload", "in-place reload failed")
    return [line for line in path.read_text(errors="replace").splitlines() if any(k in line for k in keys)]


def wait_inplace_reload(timeout=10):
    deadline = time.time() + timeout
    lines = []
    while time.time() < deadline:
        status = nsmbu.status()
        if not status.course or status.map:
            fail(f"hot reload left the course: {status}")
        lines = reload_lines()
        hard = [line for line in lines if "hard reload" in line]
        failed = [line for line in lines if "in-place reload failed" in line]
        inplace = [line for line in lines if "in place" in line]
        if hard or failed:
            fail(f"hot reload used the hard path: {lines}")
        if inplace:
            return lines
        time.sleep(0.1)
    fail(f"hot reload did not stay in place: {lines}")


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
        lines = reload_lines()
        failed = [line for line in lines if "hard reload" in line and "reloaded level" not in line]
        hard = [line for line in lines if "hard reloaded level 1-1" in line]
        if failed:
            fail(f"hard reload failed: {lines}")
        if hard and left:
            return lines
        if hard and not left:
            fail(f"Reload stayed in the course: {last}; log={lines}")
        time.sleep(0.05)
    fail(f"hard reload did not finish: left={left} last={last} log={lines}")


def wait_copy(path, stock_bytes, stock, label):
    deadline = time.time() + 10
    while time.time() < deadline and not path.is_file():
        time.sleep(0.2)
    if not path.is_file():
        overlay_shot("fail-copy.png")
        names = overlay_names()
        folder = path.parent
        present = sorted(p.name for p in folder.glob("*.szs")) if folder.is_dir() else []
        fail(f"copied pack missing: {path}; folder={present}; overlay={names}")
    if path.read_bytes() != stock_bytes:
        fail(f"copied {label} pack does not match the dump file")
    if stock.read_bytes() != stock_bytes:
        fail(f"dump {label}.szs changed")


def add_pack(pick, copy, stock, stock_bytes, label):
    EDITOR_LOG.write_text("")
    click_overlay("Add level")
    wait_overlay_name(pick)
    click_overlay(pick)
    click_overlay("Add")
    wait_copy(copy, stock_bytes, stock, label)
    wait_editor(copy)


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

    stock = stock_pack("1-1")
    stock_bytes = stock.read_bytes()
    stock2 = stock_pack("1-2")
    stock2_bytes = stock2.read_bytes()

    print(nsmbu.open(PACK), flush=True)
    nsmbu.wait_course(pack=PACK, timeout=180)
    print(nsmbu.status(), flush=True)

    nsmbu.overlay_open("mods")
    wait_overlay_name("New mod")
    names = overlay_names()
    if "No mods in the mods folder." not in names and "Open mods folder" not in names:
        fail(f"Mods tab copy missing: {names}")
    if "New level mod" in names:
        fail(f"Mods tab still has New level mod: {names}")
    nsmbu.wait_frames(15)
    overlay_shot("01-mods-empty.png")

    click_overlay("New mod")
    wait_overlay_name("Create")
    names = overlay_names()
    for needle in ("Name", "Author", "Version", "Description", "Create", "Cancel"):
        if needle not in names:
            fail(f"new mod dialog missing {needle}: {names}")
    if (MOD_DIR / "manifest.json").is_file():
        fail("New mod wrote a package before Create")
    nsmbu.wait_frames(15)
    overlay_shot("01b-new-mod-dialog.png")
    click_overlay("Create")
    deadline = time.time() + 10
    while time.time() < deadline and not (MOD_DIR / "manifest.json").is_file():
        time.sleep(0.2)
    manifest = MOD_DIR / "manifest.json"
    if not manifest.is_file():
        fail(f"manifest missing: {manifest}")
    if COPY.is_file() or COPY2.is_file():
        fail("new mod copied a level before Add level")
    text = manifest.read_text()
    for needle in (
        '"kind": "content"',
        '"format_version": 2',
        '"content_dir": "content"',
        '"id": "level-mod"',
        '"name": "Level mod"',
        '"version": "1.0.0"',
    ):
        if needle not in text:
            fail(f"manifest missing {needle}: {text}")

    wait_overlay_name("Add level")
    wait_overlay_name("Edit mod")
    names = overlay_names()
    ids = overlay_ids()
    if "Edit Mod Metadata##details-level-mod" not in ids:
        fail(f"expanded mod missing Edit Mod Metadata: {ids}")
    if "Edit Mod Metadata" not in names:
        fail(f"expanded mod missing Edit Mod Metadata name: {names}")
    if "Edit" in names:
        fail(f"level Edit visible before Edit mod: {names}")
    if "1-1  Acorn Plains Way" in names or missing_level_buttons(names, ids):
        fail(f"empty mod already lists a level: {names}")
    nsmbu.wait_overlay("Edit mod", checked=0)
    nsmbu.wait_frames(15)
    overlay_shot("02-empty-mod.png")

    click_overlay("Edit Mod Metadata##details-level-mod")
    wait_overlay_name("Save")
    names = overlay_names()
    for needle in ("Name", "Author", "Version", "Description", "Save", "Cancel"):
        if needle not in names:
            fail(f"edit mod dialog missing {needle}: {names}")
    if "Create" in names:
        fail(f"edit mod dialog still shows Create: {names}")
    nsmbu.wait_frames(15)
    overlay_shot("02b-edit-mod-dialog.png")
    click_overlay("Cancel")
    wait_overlay_name("Add level")
    text = manifest.read_text()
    if '"name": "Level mod"' not in text or '"id": "level-mod"' not in text:
        fail(f"Cancel changed the manifest: {text}")

    original = manifest.read_text()
    click_overlay("Edit Mod Metadata##details-level-mod")
    wait_overlay_name("Save")
    manifest.write_text(original.replace('"name": "Level mod"', '"name": "Other mod"'))
    click_overlay("Save")
    deadline = time.time() + 10
    text = manifest.read_text()
    while time.time() < deadline and '"name": "Level mod"' not in text:
        time.sleep(0.2)
        text = manifest.read_text()
    if '"name": "Level mod"' not in text:
        fail(f"Save did not write the dialog name: {text}")
    if '"id": "level-mod"' not in text:
        fail(f"Save changed the mod id: {text}")
    if not MOD_DIR.is_dir() or (MODS / "mods" / "other-mod").exists():
        fail("Save renamed the mod folder")
    wait_overlay_name("Add level")
    nsmbu.wait_frames(15)
    overlay_shot("02c-edit-mod-saved.png")

    click_overlay("Add level")
    wait_overlay_name(PICK)
    nsmbu.wait_frames(15)
    overlay_shot("03-add-level-picker.png")
    click_overlay(PICK)
    click_overlay("Add")
    wait_copy(COPY, stock_bytes, stock, "1-1")
    wait_editor(COPY)
    wait_overlay_name("1-1  Acorn Plains Way")
    names = overlay_names()
    if missing_level_buttons(names):
        fail(f"level buttons visible before Edit mod: {names}")
    nsmbu.wait_frames(15)
    overlay_shot("04-level-mod-row-hidden.png")
    reveal_edit_controls()
    wait_overlay_name("Edit")
    names = overlay_names()
    if "Open" not in names:
        fail(f"expanded row missing Open: {names}")
    if "Reload" not in names:
        fail(f"expanded row missing Reload: {names}")
    if "Open 1-1 in Pyamoto" in names or "Reload 1-1" in names:
        fail(f"level buttons still name the pack: {names}")
    if "Add level" not in names:
        fail(f"expanded row missing Add level: {names}")
    if "1-1  Acorn Plains Way" not in names:
        fail(f"expanded row missing level name: {names}")
    nsmbu.wait_frames(15)
    overlay_shot("04-level-mod-row.png")

    add_pack(PICK2, COPY2, stock2, stock2_bytes, "1-2")
    nsmbu.wait_overlay("Edit mod", checked=1)
    wait_overlay_name("Edit")
    names = overlay_names()
    if "1-1  Acorn Plains Way" not in names:
        fail(f"collection missing 1-1: {names}")
    if "1-2  Tilted Tunnel" not in names:
        fail(f"collection missing 1-2: {names}")
    ids = overlay_ids()
    if "Edit##1-1" not in ids or "Edit##1-2" not in ids:
        fail(f"collection missing level Edit: {ids}")
    if "Open##1-1" not in ids or "Open##1-2" not in ids:
        fail(f"collection missing Open: {ids}")
    if "Reload##1-1" not in ids or "Reload##1-2" not in ids:
        fail(f"collection missing Reload: {ids}")
    if "Edit Mod Metadata##details-level-mod" not in ids:
        fail(f"collection missing Edit Mod Metadata: {ids}")
    if "Edit Mod Metadata" not in names:
        fail(f"collection missing Edit Mod Metadata name: {names}")
    if "Open 1-2 in Pyamoto" in names or "Reload 1-2" in names:
        fail(f"level buttons still name the pack: {names}")
    nsmbu.wait_frames(15)
    overlay_shot("05-level-mod-collection.png")

    click_overlay("Add level")
    house = "1-25 Acorn Plains Toad House"
    wait_overlay_name(house)
    names = overlay_names()
    for name in names:
        if name.count("-") == 1 and name.replace("-", "").isdigit():
            fail(f"picker row has no English name: {name}")
    nsmbu.wait_frames(15)
    overlay_shot("08-toad-house-name.png")
    stock_house = stock_pack("1-25")
    copy_house = MOD_DIR / "content" / "Common" / "course_res_pack" / "1-25.szs"
    click_overlay(house)
    click_overlay("Add")
    wait_copy(copy_house, stock_house.read_bytes(), stock_house, "1-25")
    wait_editor(copy_house)
    wait_overlay_name("1-25  Acorn Plains Toad House")
    nsmbu.wait_frames(15)
    overlay_shot("09-toad-house-row.png")

    EDITOR_LOG.write_text("")
    click_overlay("Edit##1-1")
    wait_editor(COPY)

    nsmbu.overlay_close()
    before = standing_course()
    print(f"before={before}", flush=True)
    shot("06-course-before-edit.png")

    nsmbu.overlay_open("mods")
    wait_overlay_name("Edit mod")
    nsmbu.wait_overlay("Edit mod", checked=1)
    wait_overlay_name("Reload")
    nsmbu.wait_overlay("Hot reload level on change", checked=0)
    names = overlay_names()
    if "Hot reload level on change" not in names:
        fail(f"expanded mod missing Hot reload level on change: {names}")
    nsmbu.wait_frames(15)
    overlay_shot("11-hot-reload-off.png")
    if not MODIFIED.is_file():
        fail(f"modified pack missing: {MODIFIED}")
    COPY.write_bytes(MODIFIED.read_bytes())
    started = time.time()
    while time.time() - started < 1.5:
        status = nsmbu.status()
        if not status.course or status.map:
            fail(f"watch-off save left the course: {status}")
        time.sleep(0.1)
    lines = reload_lines()
    if lines:
        fail(f"save reloaded while Hot reload level on change was off: {lines}")
    nsmbu.overlay_close()
    after_off = standing_course()
    print(f"after_off={after_off}", flush=True)
    shot("07-course-after-save-watch-off.png")

    nsmbu.overlay_open("mods")
    wait_overlay_name("Edit mod")
    nsmbu.wait_overlay("Edit mod", checked=1)
    wait_overlay_name("Hot reload level on change")
    click_overlay("Hot reload level on change")
    nsmbu.wait_overlay("Hot reload level on change", checked=1)
    nsmbu.wait_frames(15)
    overlay_shot("12-hot-reload-on.png")
    COPY.write_bytes(MODIFIED.read_bytes())
    lines = wait_inplace_reload()
    print(f"watch_reload={lines[-1]}", flush=True)
    nsmbu.overlay_close()
    after = standing_course()
    print(f"after={after}", flush=True)
    shot("13-course-after-watch-reload.png")

    nsmbu.overlay_open("mods")
    wait_overlay_name("Edit mod")
    nsmbu.wait_overlay("Edit mod", checked=1)
    wait_overlay_name("Reload")
    click_overlay("Reload##1-1")
    lines = wait_hard_reload()
    print(f"button_reload={lines[-1]}", flush=True)
    standing_course()
    shot("10-course-after-reload-button.png")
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
