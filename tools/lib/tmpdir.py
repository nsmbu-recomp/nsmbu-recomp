"""Paths under the system temp directory.

`path` follows TMPDIR, TEMP, then TMP. The debugger init file uses `ide_file`
because .vscode/launch.json has to name that path without reading the environment.
"""
import os
import tempfile


def path(*parts):
    return os.path.join(tempfile.gettempdir(), "nsmbu-recomp", *parts)


def ide_file(name):
    if os.name == "nt":
        base = os.environ.get("TEMP") or os.environ.get("TMP") or tempfile.gettempdir()
    else:
        base = "/tmp"
    return os.path.join(base, "nsmbu-recomp", name)
