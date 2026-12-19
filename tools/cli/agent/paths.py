"""Repo paths used by the CLI."""
import os
import sys

CLI_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROOT = os.path.dirname(os.path.dirname(CLI_DIR))
SCRIPTING_DIR = os.path.join(ROOT, "tools", "scripting")
LIB_DIR = os.path.join(ROOT, "tools", "lib")


def ensure_nsmbu():
    if CLI_DIR not in sys.path:
        sys.path.insert(0, CLI_DIR)
    import nsmbu

    return nsmbu
