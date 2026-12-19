#!/usr/bin/env python3
"""Drive one live NSMBU debug game from the command line."""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)

from agent.main import main

if __name__ == "__main__":
    raise SystemExit(main())
