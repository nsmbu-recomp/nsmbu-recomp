#!/usr/bin/env python3
"""Smoke tests for tools/decomp helpers."""
import os
import re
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

    def test_vendor_decomp_no_port_ifdef(self):
        """vendor/decomp game sources must not branch on port-only macros or harness headers."""
        roots = [os.path.join(DECOMP, "src"), os.path.join(DECOMP, "include")]
        bad = re.compile(
            r"^\s*#\s*(if|ifdef|ifndef|elif)\b.*("
            r"NSMBU_|__has_include\s*\(\s*\"(decomp_guest|vm|ppc)\."
            r")",
            re.M,
        )
        define_bad = re.compile(r"^\s*#\s*define\s+NSMBU_", re.M)
        for root in roots:
            for dirpath, _, files in os.walk(root):
                for name in files:
                    if not name.endswith((".cpp", ".h", ".hpp")):
                        continue
                    path = os.path.join(dirpath, name)
                    with open(path, encoding="utf-8", errors="replace") as fh:
                        text = fh.read()
                    if bad.search(text):
                        self.fail("%s uses port/harness #if (keep glue in tools/verify or tools/decomp_build)" % path)
                    if define_bad.search(text):
                        self.fail("%s defines NSMBU_* before include (use external headers only)" % path)

    def test_course_task_prepare_no_ppc_comments(self):
        course_task = os.path.join(DECOMP, "src", "game", "CourseTask.cpp")
        with open(course_task, encoding="utf-8") as fh:
            text = fh.read()
        self.assertNotRegex(
            text,
            r"/\* 02[0-9A-F]{6}: [0-9A-F]{8} \*/",
            "CourseTask::prepare still embeds lifted PPC instruction words",
        )
        self.assertNotIn("kStep_024B", text)
        self.assertNotIn("call_object_if_set", text)
        self.assertNotRegex(text, r"\buint32_t v0\b")
        self.assertNotRegex(text, r"\bcr_set_s\b")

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