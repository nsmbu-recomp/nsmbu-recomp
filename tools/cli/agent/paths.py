"""Repo paths used by the CLI."""
import os
import sys

CLI_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROOT = os.path.dirname(os.path.dirname(CLI_DIR))
SCRIPTING_DIR = os.path.join(ROOT, "tools", "scripting")
SKILL_PATH = os.path.join(ROOT, ".cursor", "skills", "nsmbu-agent", "SKILL.md")


def ensure_nsmbu():
    if SCRIPTING_DIR not in sys.path:
        sys.path.insert(0, SCRIPTING_DIR)
    import nsmbu

    return nsmbu
