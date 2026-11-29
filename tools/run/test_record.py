import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import record
import replay

ROOT = record.ROOT


class RecordPlan(unittest.TestCase):
    def setUp(self):
        self._cwd = os.getcwd()
        os.chdir(ROOT)

    def tearDown(self):
        os.chdir(self._cwd)

    def test_bare_name(self):
        args, env, path = record.plan(["door"])
        self.assertEqual(path, os.path.join(ROOT, "tools", "replay", "door.replay"))
        self.assertEqual(args, [])
        self.assertEqual(env, {"NSMBU_RECORD_INPUT": path})

    def test_course_token(self):
        args, env, path = record.plan(["door", "--gdb", "1-1"])
        self.assertEqual(args, ["--gdb", "1-1"])
        self.assertEqual(env["NSMBU_RECORD_COURSE"], "1-1")
        self.assertEqual(env["NSMBU_RECORD_INPUT"], path)

    def test_name_is_course(self):
        args, env, path = record.plan(["1-1"])
        self.assertEqual(path, os.path.join(ROOT, "tools", "replay", "1-1.replay"))
        self.assertEqual(args, ["1-1"])
        self.assertEqual(env["NSMBU_RECORD_COURSE"], "1-1")

    def test_explicit_path(self):
        args, env, path = record.plan([".tmp/door.replay", "2-1"])
        self.assertEqual(path, os.path.join(ROOT, ".tmp", "door.replay"))
        self.assertEqual(args, ["2-1"])
        self.assertEqual(env["NSMBU_RECORD_COURSE"], "2-1")

    def test_user_course_wins(self):
        args, env, _path = record.plan(["1-1", "2-1"])
        self.assertEqual(args, ["2-1"])
        self.assertEqual(env["NSMBU_RECORD_COURSE"], "2-1")


class ReplayPlan(unittest.TestCase):
    def test_opens_course_token(self):
        args, env = replay.plan(["1-1"])
        self.assertEqual(args, ["1-1"])
        self.assertTrue(env["NSMBU_REPLAY_INPUT"].endswith("tools/replay/1-1.replay"))
        self.assertNotIn("NSMBU_UNCAPPED", env)

    def test_flags_before_course(self):
        args, env = replay.plan(["1-1", "--gdb", "--uncapped"])
        self.assertEqual(args, ["--gdb", "1-1"])
        self.assertEqual(env["NSMBU_UNCAPPED"], "1")

    def test_tail_after_course(self):
        args, _env = replay.plan(["1-1", "--", "--mcp"])
        self.assertEqual(args, ["1-1", "--", "--mcp"])


if __name__ == "__main__":
    unittest.main()
