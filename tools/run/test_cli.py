import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cli


class Payload(unittest.TestCase):
    def test_press_name(self):
        cmd, payload = cli.game_payload(["press", "A", "--frames", "8"])
        self.assertEqual(cmd, "press")
        self.assertEqual(payload["bits"], 0x8000)
        self.assertEqual(payload["frames"], 8)

    def test_press_hex(self):
        _, payload = cli.game_payload(["press", "8000"])
        self.assertEqual(payload["bits"], 0x8000)
        self.assertNotIn("frames", payload)

    def test_unknown_button(self):
        with self.assertRaises(SystemExit):
            cli.game_payload(["press", "Start"])

    def test_stick(self):
        cmd, payload = cli.game_payload(["rstick", "0", "-1", "--frames", "4"])
        self.assertEqual(cmd, "rstick")
        self.assertEqual(payload["x"], 0)
        self.assertEqual(payload["y"], -1)
        self.assertEqual(payload["frames"], 4)

    def test_goto(self):
        _, payload = cli.game_payload(["goto", "1-1"])
        self.assertEqual(payload, {"cmd": "goto", "place": "1-1"})

    def test_actors(self):
        _, payload = cli.game_payload(["actors", "--limit", "4", "--radius", "10"])
        self.assertEqual(payload["limit"], 4)
        self.assertEqual(payload["radius"], 10)

    def test_screenshot_default(self):
        _, payload = cli.game_payload(["screenshot"])
        self.assertTrue(payload["path"].endswith(os.path.join("nsmbu-recomp", "cli-shot.png")))


class Format(unittest.TestCase):
    def test_status_line(self):
        text = cli.status_line(
            {
                "frame": 120,
                "step": 118,
                "scene": "CourseTask",
                "course": True,
                "map": False,
                "pack": "1-1",
                "player": {"x": 1, "y": 2, "z": 3},
            }
        )
        self.assertEqual(
            text,
            "frame=120 step=118 scene=CourseTask course=1 map=0 pack=1-1 player=(1, 2, 3)",
        )

    def test_status_no_player(self):
        self.assertIn("player=none", cli.status_line({"frame": 1, "step": 1, "player": None}))

    def test_ui_marks_selection(self):
        text = cli.format_ui(
            {
                "overlay": False,
                "menu": True,
                "cursor": 1,
                "buttons": [{"index": 0, "name": "File", "selected": False}, {"index": 1, "name": "World", "selected": True}],
            }
        )
        self.assertIn("menu=1 cursor=1", text)
        self.assertIn("*1 World", text)

    def test_error_exits(self):
        with self.assertRaises(SystemExit):
            cli.show_reply("status", {"ok": False, "error": "timeout"})


class Skills(unittest.TestCase):
    def test_core_guide(self):
        path = cli.skill_file("core")
        with open(path, "r", encoding="utf-8") as guide:
            text = guide.read()
        help_text = " ".join(cli.parser().format_help().split())
        self.assertIn("skills get core", help_text)
        self.assertIn("python3 tools/run/cli.py open", text)
        self.assertIn("close", text)
        self.assertIn("core", cli.skill_names())


if __name__ == "__main__":
    unittest.main()
