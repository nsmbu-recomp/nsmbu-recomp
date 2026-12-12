import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import decomp_compare as dc


class Parse(unittest.TestCase):
    def test_position(self):
        row = dc.parse_status("12 CourseTask 0 1 1-1 10.000 20.000 0.000\n")
        self.assertEqual(row["step"], 12)
        self.assertEqual(row["scene"], "CourseTask")
        self.assertEqual(row["map"], "0")
        self.assertEqual(row["course"], "1")
        self.assertEqual(row["pack"], "1-1")
        self.assertEqual(row["pos"], "10.000 20.000 0.000")

    def test_unknown_position(self):
        row = dc.parse_status("3 Title - - - - - -")
        self.assertEqual(row["pos"], "- - -")
        self.assertEqual(row["pack"], "-")

    def test_bad_line(self):
        self.assertIsNone(dc.parse_status("not a status line"))
        self.assertIsNone(dc.parse_status(""))


class Diff(unittest.TestCase):
    def test_match(self):
        row = dc.parse_status("1 Title - - - - - -")
        messages, matched = dc.compare_maps({1: row}, {1: row})
        self.assertEqual(messages, [])
        self.assertEqual(matched, 1)

    def test_scene_and_position(self):
        left = dc.parse_status("4 Map 1 0 - 1.000 2.000 3.000")
        right = dc.parse_status("4 CourseTask 0 1 1-1 9.000 2.000 3.000")
        messages, matched = dc.compare_maps({4: left}, {4: right})
        self.assertEqual(matched, 1)
        self.assertIn(dc.format_field(4, "scene", "Map", "CourseTask"), messages)
        self.assertIn(dc.format_field(4, "pos", "1.000 2.000 3.000", "9.000 2.000 3.000"), messages)
        self.assertEqual(len(messages), 5)

    def test_missing_side(self):
        left = dc.parse_status("1 Title - - - - - -")
        right = dc.parse_status("2 Title - - - - - -")
        messages = dc.missing_messages({1: left}, {2: right})
        self.assertEqual(messages, [
            dc.format_missing(1, "decomp"),
            dc.format_missing(2, "recomp"),
        ])

    def test_many_missing_steps_collapse(self):
        left = {step: dc.parse_status("%d Title - - - - - -" % step) for step in range(1, 5)}
        messages = dc.missing_messages(left, {})
        self.assertEqual(messages[0], dc.format_missing(1, "decomp"))
        self.assertIn("3 further steps missing on decomp", messages[1])


class TailFile(unittest.TestCase):
    def test_reads_lines_appended_after_eof(self):
        with tempfile.TemporaryDirectory() as directory:
            path = os.path.join(directory, "status.txt")
            open(path, "wb").close()
            tail = dc.Tail(path)
            self.assertEqual(tail.poll(), [])
            with open(path, "ab") as handle:
                handle.write(b"1 Title - - - - - -\n")
            self.assertEqual(tail.poll(), ["1 Title - - - - - -"])
            with open(path, "ab") as handle:
                handle.write(b"2 Map 1 0 - 1.000 2.000 3.000\n")
            self.assertEqual(len(tail.poll()), 1)


if __name__ == "__main__":
    unittest.main()
