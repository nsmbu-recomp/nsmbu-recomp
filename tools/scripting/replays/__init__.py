"""Checked-in course pad timelines for NSMBU_REPLAY_INPUT."""

import importlib
import os
import tempfile

from . import format as replay_format

CATALOG = {
    "1-1": "course_1_1",
    "2-1": "course_2_1",
}


def names():
    return sorted(CATALOG)


def load(name):
    """Return a module with META and SAMPLES for a pack token such as 1-1."""
    key = str(name)
    mod_name = CATALOG.get(key)
    if mod_name is None:
        raise KeyError(f"no replay for {name!r}; known: {', '.join(names())}")
    return importlib.import_module(f".{mod_name}", __name__)


def write_text(replay):
    """Serialize a course module (or object with META/SAMPLES) to .replay text."""
    return replay_format.write_text(replay.META, replay.SAMPLES)


def materialize(replay, directory=None):
    """Write a temp .replay file and return its path for NSMBU_REPLAY_INPUT."""
    course = str(replay.META.get("course", "replay"))
    safe = course.replace("/", "_")
    if directory is None:
        directory = os.path.join(tempfile.gettempdir(), "nsmbu-recomp", "replays")
    os.makedirs(directory, exist_ok=True)
    path = os.path.join(directory, f"{safe}.replay")
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(write_text(replay))
    return path
