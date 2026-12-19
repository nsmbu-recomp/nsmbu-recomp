#!/usr/bin/env python3
"""Actor profile catalog matches ProfileInfo.cpp and lookup API."""
import json
import os
import subprocess
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "tools" / "cli"))
import nsmbu.profiles as profiles

JSON = ROOT / "tools" / "cli" / "nsmbu" / "actor_profiles.json"
BUILD = ROOT / "tools" / "scripting" / "helpers" / "build_actor_profiles.py"


class ActorProfiles(unittest.TestCase):
    def test_json_loads(self):
        self.assertTrue(JSON.is_file())
        data = json.loads(JSON.read_text(encoding="utf-8"))
        self.assertEqual(data["profile_count"], len(data["profiles"]))
        self.assertGreaterEqual(data["profile_count"], 900)

    def test_regenerate_matches_committed(self):
        before = JSON.read_text(encoding="utf-8")
        subprocess.run(
            ["python3", str(BUILD)],
            cwd=ROOT,
            check=True,
            capture_output=True,
            text=True,
        )
        after = JSON.read_text(encoding="utf-8")
        self.assertEqual(before, after, "run build_actor_profiles.py and commit JSON")

    def test_known_ids(self):
        self.assertEqual(profiles.profile_symbol(442), "Yoshi")
        self.assertEqual(profiles.profile_name(442), "rideable Yoshi")
        self.assertEqual(profiles.profile_symbol(467), "Kuribo")
        self.assertEqual(profiles.profile_name(467), "Goomba")
        self.assertEqual(profiles.profile_name(696), "Morton Koopa")

    def test_missing_id(self):
        self.assertIsNone(profiles.profile_row(99999))
        self.assertIsNone(profiles.profile_name(99999))


if __name__ == "__main__":
    unittest.main()