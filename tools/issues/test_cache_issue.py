import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cache_issue


BODY = """### Logs

[nsmbu.log](https://github.com/user-attachments/files/36179122/nsmbu.log)

<img alt="nsmbu_shot" src="https://github.com/user-attachments/assets/614733e4-c6e9-435e-9451-5259ef338217" />

https://gist.github.com/IrishBruse/22021e99236be9c1cb6cd5fc4566bc48
"""


def sample_issue():
    return {
        "number": 125,
        "title": "Game FPS and in general is slow",
        "state": "OPEN",
        "stateReason": "REOPENED",
        "author": {"login": "godbalancer-coder"},
        "labels": [{"name": "enhancement"}, {"name": "needs more info"}],
        "url": "https://github.com/nsmbu-recomp/nsmbu-recomp/issues/125",
        "updatedAt": "2026-12-10T18:48:00Z",
        "body": BODY,
        "comments": [{
            "author": {"login": "IrishBruse"},
            "createdAt": "2026-12-10T18:11:27Z",
            "url": "https://github.com/nsmbu-recomp/nsmbu-recomp/issues/125#issuecomment-1",
            "body": "Turn on Performance.",
        }],
    }


class CacheIssue(unittest.TestCase):
    def test_number_from_a_url(self):
        self.assertEqual(cache_issue.parse_number("125"), 125)
        self.assertEqual(
            cache_issue.parse_number("https://github.com/nsmbu-recomp/nsmbu-recomp/issues/125"),
            125,
        )

    def test_markdown_keeps_the_fields_the_skill_reads(self):
        text = cache_issue.render(sample_issue())
        self.assertTrue(text.startswith("# 125 Game FPS and in general is slow\n"))
        self.assertIn("- State: OPEN\n", text)
        self.assertIn("- Labels: enhancement, needs more info\n", text)
        self.assertIn("- Reason: REOPENED\n", text)
        self.assertIn("## Body\n\n" + BODY.strip(), text)
        self.assertIn("### IrishBruse 2026-12-10T18:11:27Z\n", text)
        self.assertIn("https://github.com/nsmbu-recomp/nsmbu-recomp/issues/125#issuecomment-1\n", text)
        self.assertNotIn("- Duplicate of:", text)

    def test_duplicate_line_names_the_canonical_issue(self):
        issue = sample_issue()
        issue["state"] = "CLOSED"
        issue["stateReason"] = "DUPLICATE"
        issue["duplicateOf"] = 125
        text = cache_issue.render(issue)
        self.assertIn("- Duplicate of: 125\n", text)

    def test_attachments_use_the_file_name_and_the_image_alt(self):
        found = cache_issue.attachments_in(BODY)
        names = [(item["kind"], item["name"], item["id"]) for item in found]
        self.assertEqual(names, [
            ("file", "nsmbu.log", "36179122"),
            ("file", "nsmbu_shot", ""),
            ("gist", "", "22021e99236be9c1cb6cd5fc4566bc48"),
        ])

    def test_a_repeated_name_keeps_the_attachment_id(self):
        text = (
            "[nsmbu.log](https://github.com/user-attachments/files/1/nsmbu.log)\n"
            "[nsmbu.log](https://github.com/user-attachments/files/2/nsmbu.log)\n"
        )
        named = cache_issue.assign_names(cache_issue.attachments_in(text))
        self.assertEqual([item["name"] for item in named], ["nsmbu.log", "2-nsmbu.log"])

    def test_image_without_an_extension_gains_one(self):
        self.assertEqual(cache_issue.extension_for("image/png; charset=binary"), ".png")
        self.assertEqual(cache_issue.extension_for("text/plain"), "")

    def test_refresh_drops_the_old_json_cache(self):
        with tempfile.TemporaryDirectory() as folder:
            path = os.path.join(folder, "issue.json")
            with open(path, "w", encoding="utf-8") as handle:
                handle.write("{}")
            cache_issue.clear_old_cache(folder)
            self.assertFalse(os.path.exists(path))

    def test_unsafe_names_are_dropped(self):
        self.assertEqual(cache_issue.safe_name("../slotN.bin"), "slotN.bin")
        self.assertEqual(cache_issue.safe_name(".."), "")
        self.assertEqual(cache_issue.safe_name(""), "")
