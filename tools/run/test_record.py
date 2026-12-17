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
        self.assertEqual(path, os.path.join(ROOT, ".tmp", "replay", "door.replay"))
        self.assertEqual(args, [])
        self.assertEqual(env, {"NSMBU_RECORD_INPUT": path})

    def test_course_token(self):
        args, env, path = record.plan(["door", "--gdb", "1-1"])
        self.assertEqual(args, ["--gdb", "1-1"])
        self.assertEqual(env["NSMBU_RECORD_COURSE"], "1-1")
        self.assertEqual(env["NSMBU_RECORD_INPUT"], path)

    def test_name_is_course(self):
        args, env, path = record.plan(["1-1"])
        self.assertEqual(path, os.path.join(ROOT, ".tmp", "replay", "1-1.replay"))
        self.assertEqual(args, ["1-1"])
        self.assertEqual(env["NSMBU_RECORD_COURSE"], "1-1")

    def test_explicit_path(self):
        args, env, path = record.plan(["a/door.replay", "2-1"])
        self.assertEqual(path, os.path.join(ROOT, "a", "door.replay"))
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
        path = env["NSMBU_REPLAY_INPUT"]
        self.assertTrue(path.endswith("1-1.replay"), path)
        with open(path, encoding="utf-8") as fh:
            body = fh.read()
        self.assertIn("course=1-1\n", body)
        self.assertNotIn("NSMBU_UNCAPPED", env)

    def test_opens_2_1(self):
        args, env = replay.plan(["2-1"])
        self.assertEqual(args, ["2-1"])
        path = env["NSMBU_REPLAY_INPUT"]
        with open(path, encoding="utf-8") as fh:
            self.assertIn("course=2-1\n", fh.read())

    def test_flags_before_course(self):
        args, env = replay.plan(["1-1", "--gdb", "--uncapped"])
        self.assertEqual(args, ["--gdb", "1-1"])
        self.assertEqual(env["NSMBU_UNCAPPED"], "1")

    def test_tail_after_course(self):
        args, _env = replay.plan(["1-1", "--", "--trace"])
        self.assertEqual(args, ["1-1", "--", "--trace"])

    def test_ad_hoc_file(self):
        path = os.path.join(ROOT, ".tmp", "replay-plan-test.replay")
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8") as fh:
            fh.write("version=1\ncourse=1-2\norigin=control\n")
            fh.write("# step buttons lx ly rx ry touch tx ty x y z\n")
            fh.write("0 - 0 0 0 0 0 0 0\n")
        try:
            args, env = replay.plan([path])
            self.assertEqual(args, ["1-2"])
            self.assertEqual(env["NSMBU_REPLAY_INPUT"], path)
        finally:
            os.remove(path)


if __name__ == "__main__":
    unittest.main()
