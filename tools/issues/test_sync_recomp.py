import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sync_recomp


def report(report_id, note="Controller buttons swapped", verdict="Has problems", **extra):
    data = {
        "id": report_id,
        "gameId": "nsmbu-recomp",
        "verdict": verdict,
        "version": "v0.13.0",
        "system": "Windows",
        "note": note,
        "pc": "Windows 11",
        "hasLog": False,
        "logFile": "",
        "fixedIn": "",
        "setAsideBecause": "",
        "problems": [],
    }
    data.update(extra)
    return data


class SyncRecomp(unittest.TestCase):
    def test_title_starts_with_launcher_number(self):
        title = sync_recomp.title_for(report(129952))
        self.assertTrue(title.startswith("[RL-129952] "))
        self.assertIn("v0.13.0", title)
        self.assertIn("Windows", title)

    def test_existing_title_blocks_the_same_report(self):
        existing = ["[RL-129952] old title (v0.13.0, Windows)"]
        create, skipped = sync_recomp.plan([report(129952), report(180223)], existing)
        self.assertEqual([item[0]["id"] for item in create], [180223])
        self.assertEqual(skipped[0][1], "duplicate [RL-129952]")

    def test_same_export_cannot_file_one_id_twice(self):
        create, skipped = sync_recomp.plan([report(10), report(10, note="again")], [])
        self.assertEqual(len(create), 1)
        self.assertEqual(skipped[0][1], "duplicate [RL-10]")

    def test_plays_great_and_other_games_are_not_filed(self):
        reports = [
            report(1, verdict="Plays great"),
            report(2, gameId="other-game"),
            report(3, fixedIn="v0.14.0"),
        ]
        create, skipped = sync_recomp.plan(reports, [])
        self.assertEqual(create, [])
        self.assertEqual([item[1] for item in skipped], [
            "verdict Plays great",
            "other game",
            "fixed in v0.14.0",
        ])

    def test_setup_log_omits_where_you_were(self):
        item = report(174385, verdict="Won't run", logFile="reports/x/setup.log", hasLog=True)
        self.assertTrue(sync_recomp.is_setup(item))
        body = sync_recomp.body_for(item, "setup.log", "error line\n")
        self.assertNotIn("Where you were", body)
        self.assertIn("[RL-174385]", body)
        self.assertIn("setup.log", body)
        self.assertIn("error line", body)

    def test_oversized_log_does_not_fit_the_issue_body(self):
        item = report(1)
        self.assertFalse(sync_recomp.log_fits(item, "nsmbu.log", "x" * 70000))
        self.assertTrue(sync_recomp.log_fits(item, "nsmbu.log", "short\n"))

    def test_traceback_note_does_not_become_the_title(self):
        note = "Traceback (most recent call last):\n  File \"setup.py\""
        title = sync_recomp.title_for(report(5, note=note, verdict="Won't run"))
        self.assertTrue(title.startswith("[RL-5] Won't run"))
        self.assertNotIn("Traceback", title)
