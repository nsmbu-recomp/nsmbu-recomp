#!/usr/bin/env python3
"""Headless boot for exit-at-frame checks. Set NSMBU_EXIT_AT_FRAME first."""
import os
import sys

_SCRIPTS = os.path.dirname(os.path.abspath(__file__))
if _SCRIPTS not in sys.path:
    sys.path.insert(0, _SCRIPTS)

import nsmbu

if __name__ == "__main__":
    name = sys.argv[1] if len(sys.argv) > 1 else "survey"
    raise SystemExit(nsmbu.scripted_boot(name))