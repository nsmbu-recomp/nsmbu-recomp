"""Golden checks for the nsmbu-agent CLI."""
import json
import os
import stat
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
CLI = os.path.join(HERE, "nsmbu_agent.py")
INSTALL = os.path.join(HERE, "install_agent.py")
SESSION = "agentclitest"


def run_cli(*args, stdin=None):
    return subprocess.run(
        [sys.executable, CLI, *args],
        cwd=ROOT,
        input=stdin,
        capture_output=True,
        text=True,
    )


class HelpAndUsage(unittest.TestCase):
    def test_help_is_short_and_lists_exit_codes(self):
        proc = run_cli("--help")
        self.assertEqual(proc.returncode, 0)
        self.assertIn("nsmbu-agent", proc.stdout)
        self.assertIn("-s NAME", proc.stdout)
        self.assertIn("Exit: 0 ok, 1 game, 2 usage, 4 not found, 5 conflict", proc.stdout)
        self.assertIn("session start --open 1-1 --json", proc.stdout)

    def test_unknown_command_exits_usage(self):
        proc = run_cli("nope", "now")
        self.assertEqual(proc.returncode, 2)
        self.assertIn("unknown command", proc.stderr)

    def test_missing_session_name_exits_usage(self):
        proc = run_cli("-s")
        self.assertEqual(proc.returncode, 2)
        self.assertIn("usage: -s NAME", proc.stderr)


class JsonEnvelope(unittest.TestCase):
    def test_schema_json_envelope(self):
        proc = run_cli("schema", "--json")
        self.assertEqual(proc.returncode, 0)
        payload = json.loads(proc.stdout)
        self.assertTrue(payload["ok"])
        self.assertEqual(payload["command"], "schema")
        self.assertIsNone(payload["error"])
        self.assertIn("status.get", payload["data"]["commands"])
        self.assertIn("player.connect", payload["data"]["commands"])
        self.assertEqual(payload["meta"]["nextCursor"], None)

    def test_request_id_is_echoed(self):
        proc = run_cli("--request-id", "req-9", "schema", "status", "get", "--json")
        self.assertEqual(proc.returncode, 0)
        payload = json.loads(proc.stdout)
        self.assertEqual(payload["requestId"], "req-9")
        self.assertIn("request-id=req-9", proc.stderr)

    def test_fields_project_dry_run(self):
        proc = run_cli(
            "-s",
            SESSION,
            "session",
            "start",
            "--dry-run",
            "--open",
            "1-1",
            "--fields",
            "session,open",
            "--json",
        )
        self.assertEqual(proc.returncode, 0)
        payload = json.loads(proc.stdout)
        self.assertEqual(payload["data"], {"session": SESSION, "open": "1-1"})


class SessionBinding(unittest.TestCase):
    def test_dry_run_binds_dash_s(self):
        proc = run_cli("-s", SESSION, "session", "start", "--dry-run", "--json")
        self.assertEqual(proc.returncode, 0)
        payload = json.loads(proc.stdout)
        self.assertEqual(payload["data"]["session"], SESSION)
        self.assertTrue(payload["data"]["save"].endswith(os.path.join("sessions", SESSION, "save")))

    def test_status_missing_session_exits_not_found(self):
        proc = run_cli("-s", SESSION, "status", "get", "--json")
        self.assertEqual(proc.returncode, 4)
        payload = json.loads(proc.stdout)
        self.assertFalse(payload["ok"])
        self.assertEqual(payload["error"]["code"], "NOT_FOUND")

    def test_stop_is_safe_when_already_gone(self):
        proc = run_cli("-s", SESSION, "session", "stop", "--json")
        self.assertEqual(proc.returncode, 0)
        payload = json.loads(proc.stdout)
        self.assertTrue(payload["ok"])
        self.assertTrue(payload["data"]["already"])

    def test_bad_session_name_exits_usage(self):
        proc = run_cli("-s", "../x", "session", "start", "--dry-run", "--json")
        self.assertEqual(proc.returncode, 2)
        payload = json.loads(proc.stdout)
        self.assertEqual(payload["error"]["code"], "USAGE")


class ScriptAndPy(unittest.TestCase):
    def test_script_list_includes_status(self):
        proc = run_cli("script", "list", "--json")
        self.assertEqual(proc.returncode, 0)
        payload = json.loads(proc.stdout)
        self.assertIn("status.py", payload["data"])
        self.assertNotIn("test_nsmbu.py", payload["data"])

    def test_script_run_rejects_paths_outside_scripting(self):
        proc = run_cli("script", "run", "/tmp/nope.py")
        self.assertEqual(proc.returncode, 2)
        self.assertIn("tools/scripting", proc.stderr)

    def test_script_run_rejects_missing_file(self):
        proc = run_cli("script", "run", "does-not-exist.py")
        self.assertEqual(proc.returncode, 2)
        self.assertIn("script not found", proc.stderr)

    def test_py_c_prints_and_binds_session(self):
        proc = run_cli("-s", SESSION, "py", "-c", "print(nsmbu.current().name)", "--json")
        self.assertEqual(proc.returncode, 0)
        payload = json.loads(proc.stdout)
        self.assertEqual(payload["data"]["stdout"].strip(), SESSION)
        self.assertEqual(payload["data"]["session"], SESSION)

    def test_py_does_not_inject_bare_open(self):
        proc = run_cli("-s", SESSION, "py", "-c", "print(open.__name__)")
        self.assertEqual(proc.returncode, 0)
        self.assertEqual(proc.stdout.strip(), "open")

    def test_py_stdin(self):
        proc = run_cli("-s", SESSION, "py", "-", stdin="print('stdin-ok')\n")
        self.assertEqual(proc.returncode, 0)
        self.assertEqual(proc.stdout.strip(), "stdin-ok")


class Skills(unittest.TestCase):
    def test_skills_prints_workflow(self):
        proc = run_cli("skills")
        self.assertEqual(proc.returncode, 0)
        self.assertIn("-s", proc.stdout)
        self.assertIn("session stop", proc.stdout)
        self.assertIn("docs/game/", proc.stdout)
        self.assertIn("just install-agent", proc.stdout)
        self.assertNotIn("python3 tools/cli/nsmbu_agent.py", proc.stdout)


class InstallAgent(unittest.TestCase):
    def test_install_writes_a_runnable_wrapper(self):
        with tempfile.TemporaryDirectory() as prefix:
            env = os.environ.copy()
            env["PATH"] = prefix + os.pathsep + env.get("PATH", "")
            proc = subprocess.run(
                [sys.executable, INSTALL, "--prefix", prefix],
                cwd=ROOT,
                env=env,
                capture_output=True,
                text=True,
            )
            self.assertEqual(proc.returncode, 0, proc.stderr)
            dest = os.path.join(prefix, "nsmbu-agent")
            self.assertTrue(os.path.isfile(dest))
            self.assertTrue(os.stat(dest).st_mode & stat.S_IXUSR)
            help_proc = subprocess.run(
                [sys.executable, dest, "--help"],
                cwd=ROOT,
                capture_output=True,
                text=True,
            )
            self.assertEqual(help_proc.returncode, 0, help_proc.stderr)
            self.assertIn("nsmbu-agent", help_proc.stdout)
            schema = subprocess.run(
                [sys.executable, dest, "schema", "--json"],
                cwd=ROOT,
                capture_output=True,
                text=True,
            )
            self.assertEqual(schema.returncode, 0, schema.stderr)
            payload = json.loads(schema.stdout)
            self.assertTrue(payload["ok"])
            self.assertIn("status.get", payload["data"]["commands"])

    def test_install_refuses_a_foreign_file(self):
        with tempfile.TemporaryDirectory() as prefix:
            dest = os.path.join(prefix, "nsmbu-agent")
            with open(dest, "w", encoding="utf-8") as handle:
                handle.write("not ours\n")
            env = os.environ.copy()
            env["PATH"] = prefix + os.pathsep + env.get("PATH", "")
            proc = subprocess.run(
                [sys.executable, INSTALL, "--prefix", prefix],
                cwd=ROOT,
                env=env,
                capture_output=True,
                text=True,
            )
            self.assertNotEqual(proc.returncode, 0)
            self.assertIn("already exists", proc.stderr)
            with open(dest, encoding="utf-8") as handle:
                self.assertEqual(handle.read(), "not ours\n")


if __name__ == "__main__":
    unittest.main()
