#!/usr/bin/env python3
"""Smoke tests for tools/decomp helpers."""
import os
import subprocess
import sys
import unittest

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
DECOMP = os.path.join(ROOT, "vendor", "decomp")
TOOLS = os.path.join(ROOT, "tools", "decomp")


class DecompToolsTest(unittest.TestCase):
    def test_decomp_index_runs(self):
        script = os.path.join(TOOLS, "decomp_index.py")
        r = subprocess.run(
            [sys.executable, script, DECOMP],
            cwd=ROOT,
            capture_output=True,
            text=True,
        )
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertIn("files", r.stdout)

    def test_inventory_runs(self):
        script = os.path.join(TOOLS, "inventory.py")
        r = subprocess.run(
            [sys.executable, script],
            cwd=ROOT,
            capture_output=True,
            text=True,
        )
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertIn("hook slots", r.stdout)

    def test_xref_optional_rpx(self):
        script = os.path.join(TOOLS, "xref.py")
        rpx = os.path.join(ROOT, "game", "usa-1.3.0", "code", "red-pro2.rpx")
        if not os.path.isfile(rpx):
            self.skipTest("game dump not present")
        r = subprocess.run(
            [sys.executable, script, rpx],
            cwd=ROOT,
            capture_output=True,
            text=True,
        )
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertIn("functions", r.stdout)


if __name__ == "__main__":
    unittest.main()