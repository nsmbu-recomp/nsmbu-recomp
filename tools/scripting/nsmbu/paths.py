"""Directories and save files that this package and its scripts read and write."""
import os
import shutil
import tempfile

from .errors import GameError

PACKAGE_DIR = os.path.dirname(os.path.abspath(__file__))
SCRIPTS_DIR = os.path.dirname(PACKAGE_DIR)
ROOT = os.path.dirname(os.path.dirname(SCRIPTS_DIR))
LAUNCH = os.path.join(ROOT, "tools", "run", "launch.py")
FULL_SAVE_DIR = os.path.join(ROOT, "game", "scripting-save")
SAVE_FILES = (
    os.path.join("common", "rp_savedata.dat"),
    os.path.join("user", "rp_personal_savedata.dat"),
)


def _temp(*parts):
    return os.path.join(tempfile.gettempdir(), "nsmbu-recomp", *parts)


def save_from_launch(launch):
    for i, arg in enumerate(launch):
        if arg == "--save" and i + 1 < len(launch):
            return os.path.abspath(launch[i + 1])
        if str(arg).startswith("--save="):
            return os.path.abspath(str(arg).split("=", 1)[1])
    return None


def install_full_save(save_dir, source=None):
    """Copy the pristine 100% save into `save_dir`. The source stays unread by the game."""
    source = source or FULL_SAVE_DIR
    missing = [rel for rel in SAVE_FILES if not os.path.isfile(os.path.join(source, rel))]
    if missing:
        raise GameError("100% save missing " + ", ".join(missing) + f" in {source}")
    for rel in SAVE_FILES:
        dest = os.path.join(save_dir, rel)
        os.makedirs(os.path.dirname(dest), exist_ok=True)
        shutil.copy2(os.path.join(source, rel), dest)
