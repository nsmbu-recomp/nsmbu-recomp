import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import scripting


class Calls(unittest.TestCase):
    def setUp(self):
        self._exchange = scripting.exchange
        self.seen = []

        def fake(payload):
            self.seen.append(payload)
            if payload["cmd"] == "status":
                return {
                    "ok": True,
                    "frame": 120,
                    "step": 118,
                    "scene": "CourseTask",
                    "course": True,
                    "map": False,
                    "pack": "1-1",
                    "player": {"x": 1, "y": 2, "z": 3},
                }
            if payload["cmd"] == "screenshot":
                return {"ok": True, "path": payload["path"]}
            if payload["cmd"] == "ui":
                return {
                    "ok": True,
                    "overlay": False,
                    "menu": True,
                    "cursor": 1,
                    "buttons": [
                        {"index": 0, "name": "File", "selected": False},
                        {"index": 1, "name": "World", "selected": True},
                    ],
                }
            if payload["cmd"] == "log":
                return {"ok": True, "lines": ["a", "b", "c"]}
            if payload["cmd"] == "quit":
                return {"ok": True}
            return {"ok": True}

        scripting.exchange = fake

    def tearDown(self):
        scripting.exchange = self._exchange

    def test_press_name(self):
        scripting.run_source('press("A", frames=8)')
        self.assertEqual(self.seen[0]["cmd"], "press")
        self.assertEqual(self.seen[0]["bits"], 0x8000)
        self.assertEqual(self.seen[0]["frames"], 8)

    def test_press_hex(self):
        scripting.run_source('press("8000", frames=None)')
        self.assertEqual(self.seen[0]["bits"], 0x8000)
        self.assertNotIn("frames", self.seen[0])

    def test_press_default_frames(self):
        scripting.press("B")
        self.assertEqual(self.seen[0]["frames"], 20)

    def test_unknown_button(self):
        with self.assertRaises(scripting.GameError):
            scripting.run_source('press("Start")')

    def test_stick(self):
        scripting.run_source("rstick(0, -1, frames=4)")
        self.assertEqual(self.seen[0]["cmd"], "rstick")
        self.assertEqual(self.seen[0]["x"], 0)
        self.assertEqual(self.seen[0]["y"], -1)
        self.assertEqual(self.seen[0]["frames"], 4)

    def test_goto(self):
        scripting.run_source('goto("1-1")')
        self.assertEqual(self.seen[0], {"cmd": "goto", "place": "1-1"})

    def test_actors(self):
        scripting.run_source("actors(limit=4, radius=10)")
        self.assertEqual(self.seen[0]["limit"], 4)
        self.assertEqual(self.seen[0]["radius"], 10)

    def test_screenshot_default(self):
        scripting.run_source("path = screenshot()")
        self.assertTrue(self.seen[0]["path"].endswith(os.path.join("nsmbu-recomp", "game-shot.png")))

    def test_status_object(self):
        found = scripting.status()
        self.assertEqual(found.scene, "CourseTask")
        self.assertTrue(found.course)
        self.assertFalse(found.map)
        self.assertEqual(found.pack, "1-1")
        self.assertEqual(found.player["x"], 1)
        self.assertEqual(
            str(found),
            "frame=120 step=118 scene=CourseTask course=1 map=0 pack=1-1 player=(1, 2, 3)",
        )

    def test_ui_marks_selection(self):
        text = scripting.ui()
        self.assertIn("menu=1 cursor=1", text)
        self.assertIn("*1 World", text)

    def test_log_keeps_tail(self):
        self.assertEqual(scripting.log(lines=2), "b\nc")

    def test_close(self):
        self.assertEqual(scripting.close(), "closed")
        self.assertEqual(self.seen[0]["cmd"], "quit")

    def test_picture_needs_paths(self):
        with self.assertRaises(scripting.GameError):
            scripting.picture()

    def test_failed_reply(self):
        def fail(payload, timeout):
            return {"ok": False, "error": "timeout"}

        scripting.exchange = self._exchange
        original = scripting.post
        scripting.post = fail
        try:
            with self.assertRaises(scripting.GameError):
                scripting.status()
        finally:
            scripting.post = original


class Format(unittest.TestCase):
    def test_read_url_uses_the_file_open(self):
        self.assertIsInstance(scripting.read_url(), str)

    def test_status_no_player(self):
        self.assertIn("player=none", scripting.status_line({"frame": 1, "step": 1, "player": None}))


class Session(unittest.TestCase):
    def tearDown(self):
        scripting.set_session("default")

    def test_default_url(self):
        self.assertTrue(scripting.agent_url_path().endswith(os.path.join("nsmbu-recomp", "agent.url")))
        self.assertIsNone(scripting.session_user_dir())

    def test_named_url_and_save(self):
        scripting.set_session("map")
        self.assertEqual(scripting.session_name(), "map")
        self.assertTrue(scripting.agent_url_path().endswith("agent-map.url"))
        self.assertTrue(scripting.session_user_dir().endswith(os.path.join("nsmbu", "sessions", "map")))

    def test_bad_name(self):
        with self.assertRaises(SystemExit):
            scripting.set_session("../x")

    def test_flag_selects_session(self):
        seen = []

        def fake(payload):
            seen.append(scripting.session_name())
            return {"ok": True, "frame": 1, "step": 1, "player": None}

        original = scripting.exchange
        scripting.exchange = fake
        try:
            scripting.main(["-s", "course", "-c", "status()"])
        finally:
            scripting.exchange = original
        self.assertEqual(seen, ["course"])

    def test_named_screenshot(self):
        scripting.set_session("course")
        seen = {}

        def fake(payload):
            seen.update(payload)
            return {"ok": True, "path": payload["path"]}

        original = scripting.exchange
        scripting.exchange = fake
        try:
            scripting.screenshot()
        finally:
            scripting.exchange = original
        self.assertTrue(seen["path"].endswith("game-shot-course.png"))


class Runner(unittest.TestCase):
    def test_removed_command(self):
        with self.assertRaises(SystemExit) as caught:
            scripting.main(["status"])
        self.assertIn("script", str(caught.exception))

    def test_main_prints_error(self):
        def fail(payload):
            raise scripting.GameError("timeout")

        original = scripting.exchange
        scripting.exchange = fail
        try:
            with self.assertRaises(SystemExit) as caught:
                scripting.main(["-c", "status()"])
        finally:
            scripting.exchange = original
        self.assertIn("timeout", str(caught.exception))


class FullSave(unittest.TestCase):
    def test_source_dir(self):
        self.assertTrue(scripting.FULL_SAVE_DIR.endswith(os.path.join("game", "scripting-save")))

    def _write_source(self, root, common, personal):
        for rel, data in (
            (os.path.join("common", "rp_savedata.dat"), common),
            (os.path.join("user", "rp_personal_savedata.dat"), personal),
        ):
            path = os.path.join(root, rel)
            os.makedirs(os.path.dirname(path))
            with open(path, "wb") as f:
                f.write(data)

    def test_install_copies_both_files(self):
        with tempfile.TemporaryDirectory() as tmp:
            source = os.path.join(tmp, "full-save")
            self._write_source(source, b"COMMON", b"PERSONAL")
            dest = os.path.join(tmp, "out")
            scripting.install_full_save(dest, source)
            with open(os.path.join(dest, "common", "rp_savedata.dat"), "rb") as f:
                self.assertEqual(f.read(), b"COMMON")
            with open(os.path.join(dest, "user", "rp_personal_savedata.dat"), "rb") as f:
                self.assertEqual(f.read(), b"PERSONAL")
            with open(os.path.join(source, "common", "rp_savedata.dat"), "rb") as f:
                self.assertEqual(f.read(), b"COMMON")

    def test_install_replaces_an_existing_save(self):
        with tempfile.TemporaryDirectory() as tmp:
            source = os.path.join(tmp, "full-save")
            self._write_source(source, b"NEW", b"NEWP")
            dest = os.path.join(tmp, "out")
            common = os.path.join(dest, "common", "rp_savedata.dat")
            os.makedirs(os.path.dirname(common))
            with open(common, "wb") as f:
                f.write(b"OLD")
            scripting.install_full_save(dest, source)
            with open(common, "rb") as f:
                self.assertEqual(f.read(), b"NEW")

    def test_missing_source(self):
        with self.assertRaises(scripting.GameError):
            scripting.install_full_save("/tmp", "/no/such/full-save")

    def test_named_session_save_dir(self):
        scripting.set_session("map")
        try:
            self.assertTrue(scripting.session_save_dir().endswith(
                os.path.join("nsmbu", "sessions", "map", "save")))
        finally:
            scripting.set_session("default")


if __name__ == "__main__":
    unittest.main()
