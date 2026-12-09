import os
import shutil
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sync_github


def issue(number, title="Title"):
    return {
        "number": number,
        "title": title,
        "body": "Body for %s" % number,
        "state": "OPEN",
        "url": "https://example.test/issues/%s" % number,
        "author": {"login": "player"},
        "labels": [{"name": "bug"}],
        "comments": [],
        "createdAt": "2026-12-01T00:00:00Z",
        "updatedAt": "2026-12-02T00:00:00Z",
    }


class SyncGithub(unittest.TestCase):
    def test_writes_open_issues_and_removes_closed_folders(self):
        dest = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, dest)
        closed = os.path.join(dest, "7")
        os.makedirs(closed)
        with open(os.path.join(closed, "issue.md"), "w", encoding="utf-8") as handle:
            handle.write("old")
        kept = os.path.join(dest, "notes")
        os.makedirs(kept)

        removed = sync_github.apply_sync([issue(12, "Still open"), issue(3, "Also open")], dest)

        self.assertEqual(removed, ["7"])
        self.assertFalse(os.path.exists(closed))
        self.assertTrue(os.path.isdir(kept))
        with open(os.path.join(dest, "12", "issue.md"), encoding="utf-8") as handle:
            self.assertIn("Still open", handle.read())
        with open(os.path.join(dest, "index.md"), encoding="utf-8") as handle:
            index = handle.read()
        self.assertIn("[12](12/issue.md)", index)
        self.assertNotIn("](7/", index)

    def test_comment_order(self):
        text = sync_github.render_issue({
            "number": 1,
            "title": "A | B",
            "body": "",
            "state": "OPEN",
            "url": "https://example.test/1",
            "author": {"login": "a"},
            "labels": [{"name": "bug"}, {"name": "performance"}],
            "createdAt": "2026-01-01T00:00:00Z",
            "updatedAt": "2026-01-02T00:00:00Z",
            "comments": [
                {"author": {"login": "late"}, "createdAt": "2026-02-01T00:00:00Z", "body": "second", "url": "https://example.test/c2"},
                {"author": {"login": "early"}, "createdAt": "2026-01-01T00:00:00Z", "body": "first", "url": "https://example.test/c1"},
            ],
        })
        self.assertLess(text.index("first"), text.index("second"))
        self.assertIn("Labels: bug, performance", text)
        self.assertIn("_No description._", text)


if __name__ == "__main__":
    unittest.main()
