#!/usr/bin/env python3
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import replays


class Catalog(unittest.TestCase):
    def test_names(self):
        self.assertEqual(replays.names(), ["1-1", "2-1"])

    def test_load_unknown(self):
        with self.assertRaises(KeyError):
            replays.load("9-9")


class Course11(unittest.TestCase):
    def test_meta(self):
        mod = replays.load("1-1")
        self.assertEqual(mod.META["course"], "1-1")
        self.assertEqual(mod.META["origin"], "control")
        self.assertEqual(mod.META["mode"], "small")

    def test_sample_span(self):
        samples = replays.load("1-1").SAMPLES
        self.assertEqual(len(samples), 85)
        self.assertEqual(samples[0][:2], (0, "Y"))
        self.assertEqual(samples[0][9:12], (600.0, -848.0, 3000.0))
        self.assertEqual(samples[-1][:2], (2440, "-"))
        self.assertEqual(samples[-1][9:12], (7312.0, -796.305786, 2900.0))

    def test_text_has_course_and_legend(self):
        text = replays.write_text(replays.load("1-1"))
        self.assertIn("course=1-1\n", text)
        self.assertIn("origin=control\n", text)
        self.assertIn(replays.format.LEGEND, text)
        first = [line for line in text.splitlines() if line[:1].isdigit()][0]
        self.assertTrue(first.startswith("0 Y 1 "))


class Course21(unittest.TestCase):
    def test_sample_count(self):
        mod = replays.load("2-1")
        self.assertEqual(mod.META["course"], "2-1")
        self.assertEqual(mod.META["mode"], "fire")
        self.assertEqual(len(mod.SAMPLES), 1404)
        self.assertEqual(mod.SAMPLES[0][:2], (0, "-"))
        self.assertEqual(mod.SAMPLES[-1][:2], (3289, "-"))


class Materialize(unittest.TestCase):
    def test_writes_course_file(self):
        directory = tempfile.mkdtemp()
        path = replays.materialize(replays.load("1-1"), directory=directory)
        self.assertEqual(os.path.basename(path), "1-1.replay")
        with open(path, encoding="utf-8") as fh:
            body = fh.read()
        self.assertTrue(body.startswith("version=1\n"))
        self.assertIn("course=1-1\n", body)


if __name__ == "__main__":
    unittest.main()
