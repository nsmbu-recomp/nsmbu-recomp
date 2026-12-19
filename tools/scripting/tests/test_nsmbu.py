import json
import os
import shutil
import sys
import tempfile
import unittest
from unittest import mock

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
sys.path.insert(0, os.path.join(ROOT, "tools", "cli"))
import nsmbu


def reset_session():
    nsmbu.sessions.reset()


class Calls(unittest.TestCase):
    def setUp(self):
        reset_session()
        self.session = nsmbu.session()
        self._exchange = nsmbu.commands.exchange
        self._clear_url = nsmbu.transport.clear_url
        nsmbu.transport.clear_url = lambda _session: None
        self.seen = []

        def fake(session, payload):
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
            if payload["cmd"] == "overlay":
                return {
                    "ok": True,
                    "overlay": True,
                    "tab": "cheats",
                    "items": [
                        {
                            "name": "Enable cheats",
                            "id": "Enable cheats",
                            "tab": "cheats",
                            "x0": 0.1,
                            "y0": 0.2,
                            "x1": 0.3,
                            "y1": 0.4,
                            "checked": 1,
                        },
                        {
                            "name": "Yoshi by player 1",
                            "id": "Yoshi by player 1",
                            "tab": "cheats",
                            "x0": 0.1,
                            "y0": 0.5,
                            "x1": 0.3,
                            "y1": 0.6,
                        },
                    ],
                }
            if payload["cmd"] == "overlay_click" and payload.get("name") == "Missing":
                raise nsmbu.GameError("no overlay control named Missing")
            if payload["cmd"] == "quit":
                return {"ok": True}
            return {"ok": True}

        nsmbu.commands.exchange = fake

    def tearDown(self):
        nsmbu.commands.exchange = self._exchange
        nsmbu.transport.clear_url = self._clear_url
        reset_session()

    def test_press_name(self):
        self.session.press("A", frames=8)
        self.assertEqual(self.seen[0]["cmd"], "press")
        self.assertEqual(self.seen[0]["bits"], 0x8000)
        self.assertEqual(self.seen[0]["frames"], 8)

    def test_press_hex(self):
        self.session.press("8000", frames=None)
        self.assertEqual(self.seen[0]["bits"], 0x8000)
        self.assertNotIn("frames", self.seen[0])

    def test_press_default_frames(self):
        self.session.press("B")
        self.assertEqual(self.seen[0]["frames"], 20)

    def test_unknown_button(self):
        with self.assertRaises(nsmbu.GameError):
            self.session.press("Start")

    def test_stick(self):
        self.session.rstick(0, -1, frames=4)
        self.assertEqual(self.seen[0]["cmd"], "rstick")
        self.assertEqual(self.seen[0]["x"], 0)
        self.assertEqual(self.seen[0]["y"], -1)
        self.assertEqual(self.seen[0]["frames"], 4)

    def test_goto(self):
        self.session.goto("1-1")
        self.assertEqual(self.seen[0], {"cmd": "goto", "place": "1-1"})

    def test_goto_entrance(self):
        self.session.goto("8-43", area=3, entrance=7)
        self.assertEqual(
            self.seen[0],
            {"cmd": "goto", "place": "8-43", "area": 3, "entrance": 7},
        )

    def test_reload_pack(self):
        phase = {"name": "course"}

        def fake(session, payload):
            self.seen.append(payload)
            cmd = payload["cmd"]
            if cmd == "status":
                if phase["name"] == "course":
                    return {
                        "ok": True,
                        "frame": 10,
                        "step": 10,
                        "scene": "CourseTask",
                        "course": True,
                        "map": False,
                        "pack": "1-1",
                        "course_file": 2,
                        "entrance": 5,
                        "player": {"x": 1, "y": 2, "z": 3},
                    }
                if phase["name"] == "left":
                    return {
                        "ok": True,
                        "frame": 20,
                        "step": 20,
                        "scene": "CourseSelect",
                        "course": False,
                        "map": True,
                        "pack": "1-1",
                        "player": None,
                    }
                return {
                    "ok": True,
                    "frame": 30,
                    "step": 30,
                    "scene": "CourseTask",
                    "course": True,
                    "map": False,
                    "pack": "1-1",
                    "course_file": 2,
                    "entrance": 5,
                    "player": {"x": 1, "y": 2, "z": 3},
                }
            if cmd == "leave":
                phase["name"] = "left"
                return {"ok": True}
            if cmd == "goto":
                phase["name"] = "back"
                return {"ok": True}
            return {"ok": True}

        nsmbu.commands.exchange = fake
        after = self.session.reload_pack(timeout=5)
        cmds = [p["cmd"] for p in self.seen]
        self.assertIn("leave", cmds)
        self.assertIn("goto", cmds)
        goto = next(p for p in self.seen if p["cmd"] == "goto")
        self.assertEqual(goto["place"], "1-1")
        self.assertEqual(goto["area"], 2)
        self.assertEqual(goto["entrance"], 5)
        self.assertEqual(after.pack, "1-1")
        self.assertTrue(after.course)

    def test_soft_reload_restores_pose(self):
        phase = {"name": "course"}

        def fake(session, payload):
            self.seen.append(payload)
            cmd = payload["cmd"]
            if cmd == "status":
                if phase["name"] == "course":
                    return {
                        "ok": True,
                        "frame": 10,
                        "step": 10,
                        "scene": "CourseTask",
                        "course": True,
                        "map": False,
                        "pack": "1-1",
                        "course_file": 1,
                        "entrance": 0,
                        "player": {"x": 600.0, "y": -848.0, "z": 3000.0},
                    }
                if phase["name"] == "left":
                    return {
                        "ok": True,
                        "frame": 20,
                        "step": 20,
                        "scene": "CourseSelect",
                        "course": False,
                        "map": True,
                        "pack": "1-1",
                        "player": None,
                    }
                return {
                    "ok": True,
                    "frame": 30,
                    "step": 30,
                    "scene": "CourseTask",
                    "course": True,
                    "map": False,
                    "pack": "1-1",
                    "course_file": 1,
                    "entrance": 0,
                    "player": {"x": 100.0, "y": -200.0, "z": 3000.0},
                }
            if cmd == "leave":
                phase["name"] = "left"
                return {"ok": True}
            if cmd == "goto":
                phase["name"] = "back"
                return {"ok": True}
            if cmd == "teleport":
                return {"ok": True}
            return {"ok": True}

        nsmbu.commands.exchange = fake
        after = self.session.soft_reload(timeout=5)
        tele = next(p for p in self.seen if p["cmd"] == "teleport")
        self.assertEqual(tele["x"], 600.0)
        self.assertEqual(tele["y"], -848.0)
        self.assertEqual(tele["z"], 3000.0)
        self.assertEqual(after.pack, "1-1")

    def test_soft_reload_inplace(self):
        def fake(session, payload):
            self.seen.append(payload)
            cmd = payload["cmd"]
            if cmd == "status":
                return {
                    "ok": True,
                    "frame": 10,
                    "step": 10,
                    "scene": "CourseTask",
                    "course": True,
                    "map": False,
                    "pack": "1-1",
                    "course_file": 1,
                    "entrance": 0,
                    "player": {"x": 600.0, "y": -848.0, "z": 3000.0},
                }
            if cmd == "soft_reload_inplace":
                return {"ok": True}
            return {"ok": True}

        nsmbu.commands.exchange = fake
        after = self.session.soft_reload(inplace=True)
        self.assertEqual(
            self.seen[0],
            {"cmd": "soft_reload_inplace"},
        )
        self.assertEqual(after.pack, "1-1")
        self.assertTrue(after.course)
        self.assertFalse(any(p.get("cmd") == "leave" for p in self.seen))
        self.assertFalse(any(p.get("cmd") == "goto" for p in self.seen))

    def test_open_entrance_flags(self):
        from nsmbu import game

        self.assertEqual(game._entrance_flags(None, None), [])
        self.assertEqual(game._entrance_flags(3, 11), ["--area", "3", "--entrance", "11"])
        self.assertEqual(game._entrance_flags(None, 11), ["--entrance", "11"])
        with self.assertRaises(nsmbu.GameError):
            game._entrance_flags(3, None)

    def test_teleport(self):
        self.session.teleport(100, 200, 300)
        self.assertEqual(
            self.seen[0],
            {"cmd": "teleport", "x": 100.0, "y": 200.0, "z": 300.0, "player": 0},
        )

    def test_teleport_player_two(self):
        self.session.teleport(100, 200, 300, player=2)
        self.assertEqual(self.seen[0]["player"], 1)

    def test_teleport_keeps_z(self):
        self.session.teleport(10, 20)
        self.assertEqual(self.seen[0]["cmd"], "status")
        self.assertEqual(
            self.seen[1],
            {"cmd": "teleport", "x": 10.0, "y": 20.0, "z": 3.0, "player": 0},
        )

    def test_actors(self):
        self.session.actors(limit=4, radius=10)
        self.assertEqual(self.seen[0]["limit"], 4)
        self.assertEqual(self.seen[0]["radius"], 10)

    def test_force_damage(self):
        self.session.force_damage(374)
        self.assertEqual(self.seen[0], {"cmd": "force_damage", "profile": 374})

    def test_boss_demo(self):
        self.session.boss_demo()
        self.assertEqual(self.seen[0], {"cmd": "boss_demo"})
        self.session.boss_demo(phase=3)
        self.assertEqual(self.seen[1], {"cmd": "boss_demo", "phase": 3})
        self.session.boss_demo(skip_land=True)
        self.assertEqual(self.seen[2], {"cmd": "boss_demo", "skip_land": True})

    def test_screenshot_default(self):
        path = self.session.screenshot()
        self.assertTrue(self.seen[0]["path"].endswith(os.path.join("nsmbu-recomp", "game-shot.png")))
        self.assertEqual(path, self.seen[0]["path"])

    def test_status_object(self):
        found = self.session.status()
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
        text = self.session.ui()
        self.assertIn("menu=1 cursor=1", text)
        self.assertIn("*1 World", text)

    def test_setting(self):
        self.session.setting("noclip", False)
        self.assertEqual(self.seen[0], {"cmd": "setting", "key": "noclip", "value": False})

    def test_settings(self):
        self.session.settings(cheatsEnabled=True, noclip=False, superStar=False)
        self.assertEqual(self.seen[0]["cmd"], "settings")
        self.assertEqual(
            self.seen[0]["values"],
            {"cheatsEnabled": True, "noclip": False, "superStar": False},
        )

    def test_settings_needs_keys(self):
        with self.assertRaises(nsmbu.GameError):
            self.session.settings()

    def test_overlay_open_tab(self):
        self.session.overlay_open("cheats")
        self.assertEqual(self.seen[0], {"cmd": "overlay_open", "tab": "cheats"})

    def test_overlay_open_keeps_tab(self):
        self.session.overlay_open()
        self.assertEqual(self.seen[0], {"cmd": "overlay_open"})

    def test_overlay_close(self):
        self.session.overlay_close()
        self.assertEqual(self.seen[0], {"cmd": "overlay_close"})

    def test_overlay_click_name(self):
        self.session.overlay_click("Yoshi by player 1")
        self.assertEqual(self.seen[0], {"cmd": "overlay_click", "name": "Yoshi by player 1"})

    def test_overlay_click_point(self):
        self.session.overlay_click(x=0.25, y=0.75)
        self.assertEqual(self.seen[0], {"cmd": "overlay_click", "x": 0.25, "y": 0.75})

    def test_overlay_click_needs_target(self):
        with self.assertRaises(nsmbu.GameError):
            self.session.overlay_click()

    def test_overlay_click_missing(self):
        with self.assertRaises(nsmbu.GameError):
            self.session.overlay_click("Missing", timeout=0)

    def test_overlay_object(self):
        found = self.session.overlay()
        self.assertTrue(found.open)
        self.assertEqual(found.tab, "cheats")
        self.assertEqual(found.names(), ["Enable cheats", "Yoshi by player 1"])
        self.assertEqual(found.find("Enable cheats")["checked"], 1)
        self.assertIsNone(found.find("Noclip"))
        text = str(found)
        self.assertIn("overlay=1 tab=cheats items=2", text)
        self.assertIn("Enable cheats [x]", text)

    def test_log_keeps_tail(self):
        self.assertEqual(self.session.log(lines=2), "b\nc")

    def test_close(self):
        self.assertEqual(self.session.close(), "closed")
        self.assertEqual(self.seen[0]["cmd"], "quit")

    def test_picture_needs_paths(self):
        with self.assertRaises(nsmbu.GameError):
            self.session.picture()

    def test_failed_reply(self):
        def fail(session, payload, timeout):
            return {"ok": False, "error": "timeout"}

        nsmbu.commands.exchange = self._exchange
        original = nsmbu.transport.post
        nsmbu.transport.post = fail
        try:
            with self.assertRaises(nsmbu.GameError):
                self.session.status()
        finally:
            nsmbu.transport.post = original


class Format(unittest.TestCase):
    def test_read_url_missing_file(self):
        reset_session()
        session = nsmbu.session()
        self.assertIsInstance(nsmbu.transport.read_url(session), str)

    def test_status_no_player(self):
        self.assertIn("player=none", nsmbu.status_line({"frame": 1, "step": 1, "player": None}))

    def test_status_keeps_map_and_course_fields(self):
        sample = nsmbu.Status(
            {
                "frame": 9,
                "step": 8,
                "scene": "Map",
                "course": True,
                "map": True,
                "pack": "1-1",
                "area": True,
                "area_no": 1,
                "course_file": "course1.bin",
                "entrance": 0,
                "file": 0,
                "cp": -1,
                "node": 2,
                "world": 0,
                "node_name": "W101",
                "node_x": 1.5,
                "node_y": 2.5,
                "map_x": 1.5,
                "map_y": 2.5,
                "map_lock": 0,
                "map_title": 1,
                "map_players": 1,
                "banner": "1 1 255",
                "player": {"x": 100, "y": -300, "z": 0},
            }
        )
        self.assertTrue(sample.area)
        self.assertEqual(sample.node_name, "W101")
        self.assertEqual(sample.course_file, "course1.bin")
        self.assertEqual(sample.banner, "1 1 255")
        self.assertEqual(sample.map_x, 1.5)
        self.assertNotIn("node_name", str(sample))
        self.assertIn("pack=1-1", str(sample))


class Session(unittest.TestCase):
    def tearDown(self):
        reset_session()

    def test_default_url(self):
        reset_session()
        session = nsmbu.session()
        self.assertTrue(session.url_path().endswith(os.path.join("nsmbu-recomp", "scripting.url")))
        self.assertIsNone(session.user_dir())

    def test_named_url_and_save(self):
        session = nsmbu.session("map")
        self.assertEqual(session.name, "map")
        self.assertTrue(session.url_path().endswith("scripting-map.url"))
        self.assertTrue(session.user_dir().endswith(os.path.join("nsmbu", "sessions", "map")))

    def test_bad_name(self):
        with self.assertRaises(nsmbu.GameError):
            nsmbu.session("../x")

    def test_named_screenshot(self):
        session = nsmbu.session("course")
        seen = {}

        def fake(_session, payload):
            seen.update(payload)
            return {"ok": True, "path": payload["path"]}

        original = nsmbu.commands.exchange
        nsmbu.commands.exchange = fake
        try:
            session.screenshot()
        finally:
            nsmbu.commands.exchange = original
        self.assertTrue(seen["path"].endswith("game-shot-course.png"))

    def test_two_sessions_are_independent(self):
        map_session = nsmbu.Session("map")
        course_session = nsmbu.Session("course")
        self.assertEqual(map_session.name, "map")
        self.assertEqual(course_session.name, "course")
        self.assertNotEqual(map_session.url_path(), course_session.url_path())


class ScriptedBoot(unittest.TestCase):
    def test_needs_exit_frame(self):
        env = os.environ.copy()
        env.pop("NSMBU_EXIT_AT_FRAME", None)
        with mock.patch.dict(os.environ, env, clear=True):
            self.assertEqual(nsmbu.scripted_boot("x"), 2)

    def test_needs_save(self):
        with mock.patch.dict(os.environ, {"NSMBU_EXIT_AT_FRAME": "1"}, clear=False):
            with mock.patch("nsmbu.headless.devdata.paths", return_value=("/no/user", "/no/save")):
                self.assertEqual(nsmbu.scripted_boot("x"), 2)

    def test_runs_with_env(self):
        with tempfile.TemporaryDirectory() as tmp:
            save = os.path.join(tmp, "save")
            user = os.path.join(tmp, "user")
            os.makedirs(save)
            os.makedirs(user)
            with open(os.path.join(save, "marker"), "w", encoding="utf-8") as f:
                f.write("ok")
            exe = os.path.join(tmp, "nsmbu")
            with open(exe, "w", encoding="utf-8") as f:
                f.write("")
            seen = {}

            def fake_call(cmd, cwd=None, env=None):
                seen["cmd"] = cmd
                seen["cwd"] = cwd
                seen["env"] = env
                return 0

            with mock.patch.dict(os.environ, {"NSMBU_EXIT_AT_FRAME": "100"}, clear=False):
                with mock.patch("nsmbu.headless.devdata.paths", return_value=(user, save)):
                    with mock.patch("nsmbu.headless.launch.nsmbu_exe", return_value=exe):
                        with mock.patch("nsmbu.headless.subprocess.call", side_effect=fake_call):
                            with mock.patch("nsmbu.headless.paths._temp", return_value=os.path.join(tmp, "run")):
                                self.assertEqual(nsmbu.scripted_boot("survey"), 0)
            self.assertEqual(seen["cmd"], [exe])
            self.assertEqual(seen["env"]["NSMBU_HIDDEN_WINDOWS"], "1")
            self.assertEqual(seen["env"]["NSMBU_NO_HOST_INPUT"], "1")
            self.assertTrue(os.path.isfile(os.path.join(tmp, "run", "save", "marker")))

    def test_forwards_launch_args(self):
        with tempfile.TemporaryDirectory() as tmp:
            save = os.path.join(tmp, "save")
            user = os.path.join(tmp, "user")
            os.makedirs(save)
            os.makedirs(user)
            exe = os.path.join(tmp, "nsmbu")
            with open(exe, "w", encoding="utf-8") as f:
                f.write("")
            seen = {}

            def fake_call(cmd, cwd=None, env=None):
                seen["cmd"] = cmd
                return 0

            with mock.patch.dict(os.environ, {"NSMBU_EXIT_AT_FRAME": "1"}, clear=False):
                with mock.patch("nsmbu.headless.devdata.paths", return_value=(user, save)):
                    with mock.patch("nsmbu.headless.launch.nsmbu_exe", return_value=exe):
                        with mock.patch("nsmbu.headless.subprocess.call", side_effect=fake_call):
                            with mock.patch("nsmbu.headless.paths._temp", return_value=os.path.join(tmp, "run")):
                                nsmbu.scripted_boot("x", "--", "1-1")
            self.assertEqual(seen["cmd"], [exe, "1-1"])


class FullSave(unittest.TestCase):
    def test_source_dir(self):
        self.assertTrue(nsmbu.FULL_SAVE_DIR.endswith(os.path.join("game", "scripting-save")))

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
            nsmbu.install_full_save(dest, source)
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
            nsmbu.install_full_save(dest, source)
            with open(common, "rb") as f:
                self.assertEqual(f.read(), b"NEW")

    def test_missing_source(self):
        with self.assertRaises(nsmbu.GameError):
            nsmbu.install_full_save("/tmp", "/no/such/full-save")

    def test_named_session_save_dir(self):
        session = nsmbu.session("map")
        self.assertTrue(session.save_dir().endswith(
            os.path.join("nsmbu", "sessions", "map", "save")))


class _Sample:
    def __init__(
        self,
        scene="Title",
        frame=1,
        step=1,
        pack="",
        entering="",
        course=False,
        map=False,
        area=False,
        player=None,
        node_name="",
    ):
        self.scene = scene
        self.frame = frame
        self.step = step
        self.pack = pack
        self.entering = entering
        self.course = course
        self.map = map
        self.area = area
        self.player = player
        self.node_name = node_name

    def __str__(self):
        return f"scene={self.scene} frame={self.frame}"


class WaitFailsFast(unittest.TestCase):
    def setUp(self):
        reset_session()
        self.session = nsmbu.session()
        self.session._pulse_watch = None
        self.now = [0.0]
        self.sample = _Sample()

    def clock(self):
        return self.now[0]

    def test_ready_returns(self):
        self.sample = _Sample(scene="CourseTask", pack="1-1", course=True)
        found = self.session.wait(
            lambda sample: sample.scene == "CourseTask",
            clock=self.clock,
            read=lambda: self.sample,
            pause=lambda _seconds: None,
        )
        self.assertEqual(found.scene, "CourseTask")

    def test_timeout_is_the_backstop(self):
        with self.assertRaises(nsmbu.GameError) as caught:
            self.session.wait(
                lambda sample: False,
                timeout=0,
                clock=self.clock,
                read=lambda: self.sample,
                pause=lambda _seconds: None,
            )
        self.assertIn("timeout", str(caught.exception))

    def test_still_screen_fails(self):
        def pause(_seconds):
            self.now[0] += 6

        with self.assertRaises(nsmbu.GameError) as caught:
            self.session.wait(
                lambda sample: False,
                timeout=100,
                quiet=12,
                stall=100,
                clock=self.clock,
                read=lambda: self.sample,
                pause=pause,
            )
        self.assertIn("no progress", str(caught.exception))
        self.assertLess(self.now[0], 30)

    def test_screen_change_resets_the_still_timer(self):
        def read():
            self.sample.frame += 1
            self.sample.step += 1
            if self.now[0] >= 8:
                self.sample.scene = "FileSelect"
            return self.sample

        def pause(_seconds):
            self.now[0] += 4

        with self.assertRaises(nsmbu.GameError) as caught:
            self.session.wait(
                lambda sample: False,
                timeout=100,
                quiet=12,
                stall=100,
                clock=self.clock,
                read=read,
                pause=pause,
            )
        self.assertIn("no progress", str(caught.exception))
        self.assertGreaterEqual(self.now[0], 20)

    def test_course_load_uses_the_timeout(self):
        self.sample = _Sample(scene="Map", course=True, pack="1-1")

        def read():
            self.sample.frame += 1
            self.sample.step += 1
            return self.sample

        def pause(_seconds):
            self.now[0] += 5

        with self.assertRaises(nsmbu.GameError) as caught:
            self.session.wait(
                lambda sample: False,
                timeout=20,
                quiet=12,
                stall=100,
                clock=self.clock,
                read=read,
                pause=pause,
            )
        self.assertIn("timeout", str(caught.exception))
        self.assertNotIn("no progress", str(caught.exception))

    def test_frozen_frame_fails(self):
        def pause(_seconds):
            self.now[0] += 10

        with self.assertRaises(nsmbu.GameError) as caught:
            self.session.wait(
                lambda sample: False,
                timeout=100,
                quiet=100,
                stall=20,
                clock=self.clock,
                read=lambda: self.sample,
                pause=pause,
            )
        self.assertIn("stalled", str(caught.exception))

    def test_check_fails_without_waiting(self):
        with self.assertRaises(nsmbu.GameError) as caught:
            self.session.check(
                lambda sample: sample.scene == "CourseTask", read=lambda: self.sample
            )
        self.assertIn("goal not met", str(caught.exception))
        self.assertEqual(self.now[0], 0.0)

    def test_pulse_fails_when_the_frame_freezes(self):
        self.session.pulse(self.sample, clock=self.clock)
        self.now[0] += 20
        with self.assertRaises(nsmbu.GameError) as caught:
            self.session.pulse(self.sample, clock=self.clock)
        self.assertIn("stalled", str(caught.exception))

    def test_pulse_allows_a_moving_frame(self):
        self.session.pulse(self.sample, clock=self.clock)
        self.now[0] += 20
        self.sample.frame += 1
        self.session.pulse(self.sample, clock=self.clock)

    def test_pulse_still_screen_fails(self):
        self.session.pulse(self.sample, clock=self.clock, still=True)
        self.sample.frame += 1
        self.sample.step += 1
        self.now[0] += 12
        with self.assertRaises(nsmbu.GameError) as caught:
            self.session.pulse(self.sample, clock=self.clock, still=True)
        self.assertIn("no progress", str(caught.exception))

    def test_pulse_reads_a_status_dict(self):
        sample = {"frame": 1, "step": 1, "scene": "Title"}
        self.session.pulse(sample, clock=self.clock)
        self.now[0] += 20
        sample["frame"] = 2
        self.session.pulse(sample, clock=self.clock)

    def test_fail_when_cuts_wait_early(self):
        self.sample = _Sample(scene="CourseSelect", course=False, map=True)
        self.session.fail_when(nsmbu.left_course, "mario died")

        def pause(_seconds):
            self.now[0] += 1

        with self.assertRaises(nsmbu.GameError) as caught:
            self.session.wait(
                lambda sample: False,
                timeout=100,
                quiet=100,
                stall=100,
                clock=self.clock,
                read=lambda: self.sample,
                pause=pause,
            )
        self.assertIn("mario died", str(caught.exception))
        self.assertLess(self.now[0], 5)

    def test_fail_when_ready_wins(self):
        self.sample = _Sample(scene="CourseSelect", course=False, map=True)
        self.session.fail_when(nsmbu.left_course, "mario died")
        found = self.session.wait(
            lambda sample: sample.scene == "CourseSelect",
            clock=self.clock,
            read=lambda: self.sample,
            pause=lambda _seconds: None,
        )
        self.assertEqual(found.scene, "CourseSelect")

    def test_fail_when_on_pulse(self):
        self.sample = _Sample(scene="Map", course=False, map=True)
        self.session.fail_when(nsmbu.left_course, "mario died")
        with self.assertRaises(nsmbu.GameError) as caught:
            self.session.pulse(self.sample, clock=self.clock)
        self.assertIn("mario died", str(caught.exception))

    def test_watch_quiet_shortens_still(self):
        self.session.watch(quiet=5)

        def pause(_seconds):
            self.now[0] += 3

        with self.assertRaises(nsmbu.GameError) as caught:
            self.session.wait(
                lambda sample: False,
                timeout=100,
                stall=100,
                clock=self.clock,
                read=lambda: self.sample,
                pause=pause,
            )
        self.assertIn("no progress", str(caught.exception))
        self.assertLess(self.now[0], 12)

    def test_watch_quiet_on_pulse(self):
        self.session.watch(quiet=5)
        self.session.pulse(self.sample, clock=self.clock)
        self.sample.frame += 1
        self.sample.step += 1
        self.now[0] += 5
        with self.assertRaises(nsmbu.GameError) as caught:
            self.session.pulse(self.sample, clock=self.clock)
        self.assertIn("no progress", str(caught.exception))

    def test_left_pack_helper(self):
        self.sample = _Sample(scene="CourseTask", course=True, pack="1-2")
        self.session.fail_when(nsmbu.left_pack("1-1"), "left 1-1")
        with self.assertRaises(nsmbu.GameError) as caught:
            self.session.pulse(self.sample, clock=self.clock)
        self.assertIn("left 1-1", str(caught.exception))

    def test_clear_fails(self):
        self.sample = _Sample(scene="Map", course=False, map=True)
        self.session.fail_when(nsmbu.left_course, "mario died")
        self.session.clear_fails()
        self.session.pulse(self.sample, clock=self.clock)


class NamedWait(unittest.TestCase):
    def setUp(self):
        reset_session()
        self.session = nsmbu.session()
        self.now = [0.0]
        self.sample = _Sample()

    def clock(self):
        return self.now[0]

    def wait_kwargs(self):
        return {
            "clock": self.clock,
            "read": lambda: self.sample,
            "pause": lambda _seconds: None,
        }

    def test_wait_scene_matches_pack(self):
        self.sample = _Sample(scene="CourseTask", pack="1-1", course=True)
        found = self.session.wait_scene("CourseTask", pack="1-1", **self.wait_kwargs())
        self.assertEqual(found.pack, "1-1")

    def test_wait_course_accepts_map_with_standing_player(self):
        self.sample = _Sample(
            scene="Map",
            pack="1-1",
            course=True,
            area=True,
            player={"x": 120, "y": -280, "z": 3000},
        )
        found = self.session.wait_course(pack="1-1", **self.wait_kwargs())
        self.assertEqual(found.scene, "Map")
        self.assertTrue(nsmbu.course_ready(found, pack="1-1"))

    def test_wait_course_rejects_map_pose(self):
        self.sample = _Sample(
            scene="Map",
            pack="1-1",
            course=True,
            area=True,
            player={"x": 0, "y": 0, "z": 3000},
        )
        with self.assertRaises(nsmbu.GameError) as caught:
            self.session.wait_course(pack="1-1", timeout=0, **self.wait_kwargs())
        self.assertIn("timeout", str(caught.exception))

    def test_wait_player_needs_standing_pose(self):
        self.sample = _Sample(player={"x": 200, "y": -400, "z": 0})
        found = self.session.wait_player(**self.wait_kwargs())
        self.assertEqual(found.player["x"], 200)

    def test_wait_map_matches_node(self):
        self.sample = _Sample(scene="Map", map=True, node_name="W1M0")
        found = self.session.wait_map(node="W1M0", **self.wait_kwargs())
        self.assertEqual(found.node_name, "W1M0")

    def test_wait_step_advances(self):
        samples = [
            _Sample(frame=10, step=10),
            _Sample(frame=12, step=12),
            _Sample(frame=20, step=20),
        ]

        def read():
            sample = samples[0]
            if len(samples) > 1:
                samples.pop(0)
            self.sample = sample
            return sample

        found = self.session.wait_step(
            8,
            clock=self.clock,
            read=read,
            pause=lambda _seconds: None,
        )
        self.assertEqual(found.step, 20)

    def test_wait_frames_advances(self):
        samples = [
            _Sample(frame=10, step=10),
            _Sample(frame=12, step=12),
            _Sample(frame=20, step=20),
        ]

        def read():
            sample = samples[0]
            if len(samples) > 1:
                samples.pop(0)
            self.sample = sample
            return sample

        found = self.session.wait_frames(
            8,
            clock=self.clock,
            read=read,
            pause=lambda _seconds: None,
        )
        self.assertEqual(found.frame, 20)

    def test_wait_overlay_uses_quiet_none(self):
        closed = nsmbu.Overlay({"overlay": False, "tab": "", "items": []})
        opened = nsmbu.Overlay(
            {
                "overlay": True,
                "tab": "cheats",
                "items": [{"name": "Enable cheats", "checked": 1}],
            }
        )
        self.session.status = lambda: _Sample(
            scene="CourseTask", frame=int(self.now[0]) + 4, step=int(self.now[0]) + 4
        )
        polls = [0]

        def read():
            polls[0] += 1
            if self.now[0] >= 20:
                return opened
            return closed

        def pause(_seconds):
            self.now[0] += 20

        found = self.session.wait_overlay(
            "Enable cheats",
            checked=1,
            timeout=40,
            clock=self.clock,
            pause=pause,
            stall=100,
            read=read,
        )
        self.assertTrue(found.open)
        item = found.find("Enable cheats")
        self.assertEqual(item.get("checked"), 1)
        self.assertGreaterEqual(self.now[0], 20)
        self.assertGreaterEqual(polls[0], 2)

    def test_wait_overlay_timeout_without_control(self):
        overlay = nsmbu.Overlay({"overlay": True, "tab": "cheats", "items": []})
        self.session.status = lambda: _Sample(frame=1, step=1)
        with self.assertRaises(nsmbu.GameError) as caught:
            self.session.wait_overlay(
                "Enable cheats",
                timeout=0,
                clock=self.clock,
                pause=lambda _seconds: None,
                stall=100,
                read=lambda: overlay,
            )
        self.assertIn("timeout", str(caught.exception))


class SessionOwnership(unittest.TestCase):
    """Stale URL files must not attach to or quit another session's game."""

    def setUp(self):
        self.tmp = tempfile.mkdtemp()
        self._temp = nsmbu.paths._temp
        nsmbu.paths._temp = lambda *parts: os.path.join(self.tmp, *parts) if parts else self.tmp

    def tearDown(self):
        nsmbu.paths._temp = self._temp
        shutil.rmtree(self.tmp, ignore_errors=True)
        reset_session()

    def _write_url(self, session_name, url, mtime_ns):
        session = nsmbu.Session(session_name)
        path = session.url_path()
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8") as f:
            f.write(url + "\n")
        os.utime(path, ns=(mtime_ns, mtime_ns))
        return session

    def test_newest_url_owns_the_port(self):
        url = "http://127.0.0.1:47616/cmd"
        self._write_url("cloud69", url, 1_000)
        self._write_url("bowser77", url, 2_000)
        self.assertEqual(nsmbu.transport.owner_of_endpoint("127.0.0.1:47616"), "bowser77")

    def test_stale_url_is_not_live(self):
        url = "http://127.0.0.1:47616/cmd"
        stale = self._write_url("cloud69", url, 1_000)
        self._write_url("bowser77", url, 2_000)

        def fake_port_open(_url):
            return True

        def fake_process_session(_url, name):
            return "bowser77"

        original_port = nsmbu.transport._port_open
        original_proc = nsmbu.transport._process_session
        nsmbu.transport._port_open = fake_port_open
        nsmbu.transport._process_session = fake_process_session
        nsmbu.transport._confirmed.clear()
        try:
            self.assertEqual(nsmbu.transport.live_url(nsmbu.Session("bowser77")), url)
            self.assertEqual(nsmbu.transport.live_url(stale), "")
            self.assertFalse(os.path.exists(stale.url_path()))
            self.assertTrue(nsmbu.transport.listener_accepts(nsmbu.Session("bowser77")))
            self.assertFalse(nsmbu.transport.listener_accepts(nsmbu.Session("cloud69")))
        finally:
            nsmbu.transport._port_open = original_port
            nsmbu.transport._process_session = original_proc
            nsmbu.transport._confirmed.clear()

    def test_newer_stale_mtime_still_refuses(self):
        """A touched stale URL must not beat the live process session name."""
        url = "http://127.0.0.1:47616/cmd"
        owner = self._write_url("bowser77", url, 1_000)
        stale = self._write_url("cloud69", url, 9_000)

        def fake_port_open(_url):
            return True

        def fake_process_session(_url, name):
            return "bowser77"

        original_port = nsmbu.transport._port_open
        original_proc = nsmbu.transport._process_session
        nsmbu.transport._port_open = fake_port_open
        nsmbu.transport._process_session = fake_process_session
        nsmbu.transport._confirmed.clear()
        try:
            self.assertEqual(nsmbu.transport.live_url(owner), url)
            self.assertEqual(nsmbu.transport.live_url(stale), "")
            self.assertFalse(os.path.exists(stale.url_path()))
            self.assertTrue(os.path.exists(owner.url_path()))
            with self.assertRaises(nsmbu.GameError) as caught:
                nsmbu.transport.post(stale, {"cmd": "quit"}, 1)
            self.assertIn("game is not open", str(caught.exception))
        finally:
            nsmbu.transport._port_open = original_port
            nsmbu.transport._process_session = original_proc
            nsmbu.transport._confirmed.clear()

    def test_post_refuses_stale_session(self):
        url = "http://127.0.0.1:47616/cmd"
        stale = self._write_url("cloud69", url, 1_000)
        self._write_url("bowser77", url, 2_000)

        def fake_port_open(_url):
            return True

        def fake_process_session(_url, name):
            return "bowser77"

        original_port = nsmbu.transport._port_open
        original_proc = nsmbu.transport._process_session
        nsmbu.transport._port_open = fake_port_open
        nsmbu.transport._process_session = fake_process_session
        nsmbu.transport._confirmed.clear()
        try:
            with self.assertRaises(nsmbu.GameError) as caught:
                nsmbu.transport.post(stale, {"cmd": "quit"}, 1)
            self.assertIn("game is not open", str(caught.exception))
        finally:
            nsmbu.transport._port_open = original_port
            nsmbu.transport._process_session = original_proc
            nsmbu.transport._confirmed.clear()

    def test_post_sends_session_name(self):
        url = "http://127.0.0.1:47616/cmd"
        session = self._write_url("play", url, 1_000)
        seen = {}

        def fake_port_open(_url):
            return True

        def fake_process_session(_url, name):
            return name

        class FakeResp:
            def __enter__(self):
                return self

            def __exit__(self, *args):
                return False

            def read(self):
                return b'{"ok":true,"session":"play"}'

        def fake_urlopen(req, timeout=None):
            seen["body"] = json.loads(req.data.decode())
            seen["url"] = req.full_url
            return FakeResp()

        original_port = nsmbu.transport._port_open
        original_proc = nsmbu.transport._process_session
        original_urlopen = nsmbu.transport.urllib.request.urlopen
        nsmbu.transport._port_open = fake_port_open
        nsmbu.transport._process_session = fake_process_session
        nsmbu.transport.urllib.request.urlopen = fake_urlopen
        nsmbu.transport._confirmed.clear()
        try:
            nsmbu.transport.post(session, {"cmd": "status"}, 1)
        finally:
            nsmbu.transport._port_open = original_port
            nsmbu.transport._process_session = original_proc
            nsmbu.transport.urllib.request.urlopen = original_urlopen
            nsmbu.transport._confirmed.clear()
        self.assertEqual(seen["body"]["cmd"], "status")
        self.assertEqual(seen["body"]["session"], "play")
        self.assertEqual(seen["url"], url)

    def test_session_of_pid_reads_environ(self):
        environ = b"HOME=/tmp\0NSMBU_SESSION=bowser77\0PWD=/tmp\0"
        with mock.patch("builtins.open", mock.mock_open(read_data=environ)):
            self.assertEqual(nsmbu.transport._session_of_pid(1234), "bowser77")
        with mock.patch("builtins.open", mock.mock_open(read_data=b"HOME=/tmp\0")):
            self.assertEqual(nsmbu.transport._session_of_pid(1234), "default")

    def test_wrong_session_reply_clears_stale_url(self):
        url = "http://127.0.0.1:47616/cmd"
        stale = self._write_url("cloud69", url, 9_000)

        def fake_port_open(_url):
            return True

        def fake_raw_post(_url, payload, timeout):
            return {"ok": False, "error": "wrong session"}

        original_port = nsmbu.transport._port_open
        original_raw = nsmbu.transport._raw_post
        nsmbu.transport._port_open = fake_port_open
        nsmbu.transport._raw_post = fake_raw_post
        nsmbu.transport._confirmed.clear()
        try:
            self.assertEqual(nsmbu.transport.live_url(stale), "")
            self.assertFalse(os.path.exists(stale.url_path()))
        finally:
            nsmbu.transport._port_open = original_port
            nsmbu.transport._raw_post = original_raw
            nsmbu.transport._confirmed.clear()


class SessionFlag(unittest.TestCase):
    def setUp(self):
        reset_session()

    def tearDown(self):
        reset_session()

    def test_s_strips_and_locks(self):
        out = nsmbu.sessions._take_session_args(["press_a.py", "-s", "play", "extra"])
        self.assertEqual(out, ["press_a.py", "extra"])
        session = nsmbu.session("other")
        self.assertEqual(session.name, "play")
        self.assertEqual(nsmbu.cli_session(), "play")

    def test_long_flag(self):
        out = nsmbu.sessions._take_session_args(["press_a.py", "--session", "map"])
        self.assertEqual(out, ["press_a.py"])
        self.assertEqual(nsmbu.cli_session(), "map")

    def test_bad_name(self):
        with self.assertRaises(SystemExit) as caught:
            nsmbu.sessions._take_session_args(["s.py", "-s", "../x"])
        self.assertIn("bad session name", str(caught.exception))

    def test_given_twice(self):
        with self.assertRaises(SystemExit):
            nsmbu.sessions._take_session_args(["s.py", "-s", "a", "--session", "b"])

    def test_missing_name(self):
        with self.assertRaises(SystemExit):
            nsmbu.sessions._take_session_args(["s.py", "-s"])

    def test_no_flag_uses_the_default_name(self):
        out = nsmbu.sessions._take_session_args(["s.py", "1-1"])
        self.assertEqual(out, ["s.py", "1-1"])
        self.assertIsNone(nsmbu.cli_session())
        session = nsmbu.session("course")
        self.assertEqual(session.name, "course")

    def test_package_lives_under_cli(self):
        self.assertTrue(nsmbu.PACKAGE_DIR.endswith(os.path.join("tools", "cli", "nsmbu")))
        self.assertTrue(nsmbu.SCRIPTS_DIR.endswith(os.path.join("tools", "scripting")))
        self.assertTrue(os.path.isdir(os.path.join(nsmbu.ROOT, "tools", "cli", "nsmbu")))

    def test_owns_only_scripts_here(self):
        here = nsmbu.SCRIPTS_DIR
        self.assertTrue(nsmbu.sessions._owns_session_flag(os.path.join(here, "checks", "status.py")))
        self.assertFalse(nsmbu.sessions._owns_session_flag(os.path.join(here, "tests", "test_nsmbu.py")))
        self.assertFalse(nsmbu.sessions._owns_session_flag(os.path.join(here, "tests", "test_ground_shift.py")))
        self.assertFalse(nsmbu.sessions._owns_session_flag(os.path.join(here, "nsmbu", "__init__.py")))
        self.assertFalse(nsmbu.sessions._owns_session_flag("/tmp/status.py"))
        self.assertTrue(
            nsmbu.sessions._owns_session_flag(os.path.join(here, "repro", "kpad_channel0.py"))
        )

    def test_session_parses_argv_on_a_script(self):
        saved = sys.argv
        script = os.path.join(nsmbu.SCRIPTS_DIR, "checks", "status.py")
        sys.argv = [script, "-s", "play", "1-1"]
        try:
            session = nsmbu.session("other")
            self.assertEqual(sys.argv, [script, "1-1"])
            self.assertEqual(nsmbu.cli_session(), "play")
            self.assertEqual(session.name, "play")
        finally:
            sys.argv = saved

    def test_session_skips_other_programs(self):
        saved = sys.argv
        original = ["/usr/bin/python3", "-m", "unittest", "discover", "-s", "tools"]
        sys.argv = list(original)
        try:
            session = nsmbu.session("course")
            self.assertEqual(sys.argv, original)
            self.assertIsNone(nsmbu.cli_session())
            self.assertEqual(session.name, "course")
        finally:
            sys.argv = saved


class ModuleApi(unittest.TestCase):
    def setUp(self):
        reset_session()
        self._exchange = nsmbu.commands.exchange
        self.seen = []

        def fake(session, payload):
            self.seen.append((session.name, payload))
            if payload["cmd"] == "status":
                return {
                    "ok": True,
                    "frame": 12,
                    "step": 11,
                    "scene": "CourseTask",
                    "course": True,
                    "map": False,
                    "pack": "1-1",
                    "player": {"x": 1, "y": 2, "z": 3},
                }
            return {"ok": True}

        nsmbu.commands.exchange = fake

    def tearDown(self):
        nsmbu.commands.exchange = self._exchange
        reset_session()

    def test_module_calls_use_the_bound_session(self):
        nsmbu.bind("play")
        nsmbu.press("A", frames=4)
        self.assertEqual(self.seen[0][0], "play")
        self.assertEqual(self.seen[0][1]["cmd"], "press")

    def test_session_sets_the_current_name(self):
        nsmbu.session("map")
        self.assertEqual(nsmbu.current().name, "map")
        nsmbu.status()
        self.assertEqual(self.seen[0][0], "map")

    def test_bind_locks_session_calls(self):
        nsmbu.bind("play")
        self.assertEqual(nsmbu.session("noclip").name, "play")
        self.assertEqual(nsmbu.current().name, "play")

    def test_action_calls_chain(self):
        nsmbu.bind("play")
        handle = nsmbu.press("A").stick(1, 0, frames=8)
        self.assertEqual(handle.name, "play")
        self.assertEqual([item[1]["cmd"] for item in self.seen], ["press", "stick"])

    def test_query_calls_keep_their_values(self):
        nsmbu.bind("play")
        sample = nsmbu.status()
        self.assertEqual(sample.scene, "CourseTask")
        self.assertEqual(sample.pack, "1-1")

    def test_cached_session_keeps_fail_when(self):
        first = nsmbu.session("play")
        first.fail_when(lambda _sample: False, "unused")
        second = nsmbu.session("play")
        self.assertIs(first, second)
        self.assertEqual(len(second._fails), 1)

    def test_open_print_uses_the_status_line(self):
        nsmbu.bind("play")

        def fake_open(session, *args, **kwargs):
            return nsmbu.Status(
                {
                    "frame": 12,
                    "step": 11,
                    "scene": "CourseTask",
                    "course": True,
                    "map": False,
                    "pack": "1-1",
                    "player": {"x": 1, "y": 2, "z": 3},
                }
            )

        original = nsmbu.game.open
        nsmbu.game.open = fake_open
        try:
            handle = nsmbu.open("1-1")
        finally:
            nsmbu.game.open = original
        self.assertIn("pack=1-1", str(handle))

    def test_game_module_stays_the_submodule(self):
        from nsmbu import game

        self.assertTrue(callable(game.open))
        self.assertTrue(hasattr(game, "_entrance_flags"))


def _write_png(path, width, height):
    import struct
    import zlib

    def chunk(tag, data):
        crc = zlib.crc32(tag + data) & 0xFFFFFFFF
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", crc)

    ihdr = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    raw = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IEND", b"")
    with open(path, "wb") as handle:
        handle.write(raw)


class LibraryHelpers(unittest.TestCase):
    def setUp(self):
        reset_session()
        self.tmp = tempfile.mkdtemp()
        self.session = nsmbu.session("libhelp")
        self._exchange = nsmbu.commands.exchange
        self.seen = []

        def fake(_session, payload):
            self.seen.append(payload)
            if payload["cmd"] == "screenshot":
                return {"ok": True, "path": payload["path"]}
            if payload["cmd"] == "actors":
                return {
                    "ok": True,
                    "actors": [
                        {
                            "profile": 467,
                            "x": 10,
                            "y": -20,
                            "z": 0,
                            "vx": 1,
                            "vy": 0,
                            "vz": 0,
                        },
                        {
                            "profile": 442,
                            "x": 30,
                            "y": -40,
                            "z": 0,
                            "vx": 0,
                            "vy": 0,
                            "vz": 0,
                        },
                    ],
                }
            if payload["cmd"] == "settings":
                return {"ok": True}
            return {"ok": True}

        nsmbu.commands.exchange = fake

    def tearDown(self):
        nsmbu.commands.exchange = self._exchange
        shutil.rmtree(self.tmp, ignore_errors=True)
        reset_session()

    def test_named_settings_path(self):
        path = self.session.settings_path()
        self.assertTrue(path.endswith(os.path.join("nsmbu", "sessions", "libhelp", "settings.ini")))

    def test_boot_settings_merges_and_writes_bools(self):
        path = os.path.join(self.tmp, "settings.ini")
        with open(path, "w", encoding="utf-8") as handle:
            handle.write("# keep\nresScale=1\nnoclip=1\n")
        self.session.settings_path = lambda: path
        written = self.session.boot_settings(resScale=2, noclip=False, superStar=False)
        self.assertEqual(written, path)
        with open(path, encoding="utf-8") as handle:
            text = handle.read()
        self.assertIn("# keep", text)
        self.assertIn("resScale=2", text)
        self.assertIn("noclip=0", text)
        self.assertIn("superStar=0", text)

    def test_clear_boot_cheats(self):
        path = os.path.join(self.tmp, "settings.ini")
        self.session.settings_path = lambda: path
        self.session.clear_boot_cheats()
        with open(path, encoding="utf-8") as handle:
            text = handle.read()
        self.assertIn("noclip=0", text)
        self.assertIn("superStar=0", text)

    def test_screenshot_sends_drc_and_ahead(self):
        path = os.path.join(self.tmp, "pad.png")
        self.session.screenshot(path, drc=True, ahead=4)
        self.assertEqual(self.seen[0]["cmd"], "screenshot")
        self.assertTrue(self.seen[0]["drc"])
        self.assertEqual(self.seen[0]["ahead"], 4)

    def test_screenshot_waits_for_png_size(self):
        path = os.path.join(self.tmp, "tv.png")

        def fake(_session, payload):
            self.seen.append(payload)
            _write_png(payload["path"], 1280, 720)
            return {"ok": True, "path": payload["path"]}

        nsmbu.commands.exchange = fake
        written = self.session.screenshot(path, size=(1280, 720), timeout=1)
        self.assertEqual(written, path)
        self.assertEqual(nsmbu.commands.png_size(path), (1280, 720))

    def test_screenshot_size_mismatch_fails(self):
        path = os.path.join(self.tmp, "tv.png")

        def fake(_session, payload):
            _write_png(payload["path"], 640, 360)
            return {"ok": True, "path": payload["path"]}

        nsmbu.commands.exchange = fake
        with self.assertRaises(nsmbu.GameError) as caught:
            self.session.screenshot(path, size=(1280, 720), timeout=0.2)
        self.assertIn("screenshot not ready", str(caught.exception))

    def test_actor_rows_and_find_profile(self):
        rows = self.session.actor_rows(limit=8, radius=400)
        self.assertEqual(self.seen[0]["limit"], 8)
        self.assertEqual(rows[0]["profile"], 467)
        found = self.session.find_profile(442, limit=8)
        self.assertEqual(found["x"], 30)
        self.assertIsNone(self.session.find_profile(1, limit=8))
        text = self.session.actors(limit=8)
        self.assertIn("profile=467", text)

    def test_fly_cheats_sets_live_keys(self):
        self.session.fly_cheats()
        self.assertEqual(self.seen[0]["cmd"], "settings")
        self.assertEqual(
            self.seen[0]["values"],
            {
                "cheatsEnabled": True,
                "noclip": True,
                "infiniteTime": True,
                "superStar": False,
            },
        )

    def test_reach_map_returns_when_already_ready(self):
        ready = nsmbu.Status(
            {
                "frame": 10,
                "step": 10,
                "scene": "Map",
                "map": True,
                "course": False,
                "node_name": "W101",
            }
        )
        self.session.open = lambda *a, **k: ready
        self.session.status = lambda: ready
        found = self.session.reach_map()
        self.assertEqual(found.node_name, "W101")

    def test_reach_map_raises_when_course_live(self):
        live = nsmbu.Status(
            {
                "frame": 10,
                "step": 10,
                "scene": "Map",
                "map": False,
                "course": True,
                "area": True,
                "pack": "1-1",
                "player": {"x": 120, "y": -280, "z": 3000},
            }
        )
        self.session.open = lambda *a, **k: live
        self.session.status = lambda: live
        with self.assertRaises(nsmbu.GameError) as caught:
            self.session.reach_map()
        self.assertIn("course is live", str(caught.exception))

    def test_menu_quit_sends_pause_sequence(self):
        poses = [
            nsmbu.Status(
                {
                    "frame": 1,
                    "step": 1,
                    "scene": "CourseTask",
                    "course": True,
                    "player": {"x": 100, "y": -300, "z": 0},
                }
            ),
            nsmbu.Status(
                {
                    "frame": 2,
                    "step": 2,
                    "scene": "CourseTask",
                    "course": True,
                    "player": {"x": 100, "y": -300, "z": 0},
                }
            ),
        ]
        mapped = nsmbu.Status(
            {
                "frame": 3,
                "step": 3,
                "scene": "Map",
                "map": True,
                "course": False,
                "node_name": "W102",
            }
        )
        self.session.wait_frames = lambda n, timeout=None, **kwargs: mapped
        self.session.status = lambda: poses.pop(0) if poses else mapped
        pressed = []
        self.session.press = lambda button, frames=20, player=1: pressed.append(button)
        sticks = []
        self.session.stick = lambda x, y, frames=20, player=1: sticks.append((x, y, frames))
        self.session.wait_map = lambda timeout=20, **kwargs: mapped
        found = self.session.menu_quit()
        self.assertEqual(pressed, ["Plus", "A", "Right", "A"])
        self.assertEqual(sticks, [(0, -1, 12)])
        self.assertEqual(found.node_name, "W102")

    def test_module_exports_new_helpers(self):
        for name in (
            "boot_settings",
            "clear_boot_cheats",
            "actor_rows",
            "find_profile",
            "reach_map",
            "menu_quit",
            "fly_cheats",
            "wait_step",
        ):
            self.assertTrue(hasattr(nsmbu, name), name)


if __name__ == "__main__":
    unittest.main()
