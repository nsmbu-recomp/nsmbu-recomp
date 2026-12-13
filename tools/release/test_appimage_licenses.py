#!/usr/bin/env python3
"""The AppImage runtime's license texts: appimage.py puts them into the AppImage's
third-party-licenses/, and guard.py rejects an AppImage tree without them (or with changed ones)."""
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import appimage  # noqa: E402
import guard  # noqa: E402


class RuntimeLicenses(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        pkg = os.path.join(self.tmp.name, "NSMBU-test-linux-x86_64")
        os.makedirs(os.path.join(pkg, "third-party-licenses"))
        with open(os.path.join(pkg, "third-party-licenses", "README.txt"), "w") as f:
            f.write("Third-party software in this package and its license files:\n")
        with open(os.path.join(pkg, "nsmbu-launcher"), "w") as f:
            f.write("#!/bin/sh\n")
        self.appdir = os.path.join(self.tmp.name, "AppDir")
        appimage.make_appdir(pkg, self.appdir)
        self.lic = os.path.join(self.appdir, "third-party-licenses")

    def tearDown(self):
        self.tmp.cleanup()

    def license_problems(self, path):
        problems, _ = guard.scan(path)
        return [p for p in problems if "license" in p]

    def test_the_build_ships_every_text_unchanged(self):
        names = appimage.runtime_license_files()
        self.assertIn("AppImage-runtime-README.txt", names)
        for name in names:
            with open(os.path.join(self.lic, name), "rb") as a, \
                    open(os.path.join(appimage.RUNTIME_LICENSES, name), "rb") as b:
                self.assertEqual(a.read(), b.read(), name)
        with open(os.path.join(self.lic, "README.txt")) as f:
            index = f.read()
        self.assertIn("AppImage-runtime-README.txt", index)
        self.assertIn("AppImage-runtime-libfuse-LGPL-2.1.txt", index)
        self.assertEqual(self.license_problems(self.appdir), [])

    def test_guard_rejects_a_missing_text(self):
        os.remove(os.path.join(self.lic, "AppImage-runtime-libfuse-LGPL-2.1.txt"))
        problems = self.license_problems(self.appdir)
        self.assertEqual(len(problems), 1, problems)
        self.assertIn("AppImage-runtime-libfuse-LGPL-2.1.txt", problems[0])

    def test_guard_rejects_a_changed_text(self):
        with open(os.path.join(self.lic, "AppImage-runtime-zlib-Zlib.txt"), "a") as f:
            f.write("changed\n")
        problems = self.license_problems(self.appdir)
        self.assertEqual(len(problems), 1, problems)
        self.assertIn("differs", problems[0])

    def test_guard_rejects_an_appimage_without_any(self):
        shutil.rmtree(self.lic)
        self.assertEqual(len(self.license_problems(self.appdir)), len(appimage.runtime_license_files()))

    def test_a_tree_without_apprun_needs_none(self):
        shutil.rmtree(self.lic)
        os.remove(os.path.join(self.appdir, "AppRun"))
        self.assertEqual(self.license_problems(self.appdir), [])

    @unittest.skipIf(sys.platform == "win32", "a shebang AppImage does not run on Windows")
    def test_guard_scans_an_appimage_file(self):
        image = os.path.join(self.tmp.name, "NSMBU-test.AppImage")
        appdir = self.appdir
        with open(image, "w") as f:
            f.write("""#!/usr/bin/env python3
import os, shutil, sys
if len(sys.argv) > 1 and sys.argv[1] == "--appimage-extract":
    shutil.copytree(os.environ["NSMBU_TEST_APPDIR"], "squashfs-root")
    sys.exit(0)
sys.exit(1)
""")
        os.chmod(image, 0o755)
        env = os.environ.get("NSMBU_TEST_APPDIR")
        os.environ["NSMBU_TEST_APPDIR"] = appdir
        try:
            # Publish passes dist/*.AppImage. Extraction runs in another directory.
            problems, count = guard.scan(os.path.relpath(image))
        finally:
            if env is None:
                os.environ.pop("NSMBU_TEST_APPDIR", None)
            else:
                os.environ["NSMBU_TEST_APPDIR"] = env
        self.assertEqual([p for p in problems if "license" in p], [])
        self.assertGreater(count, 0)

    def test_guard_reads_an_appimage_it_cannot_run(self):
        if not shutil.which("mksquashfs") or not shutil.which("unsquashfs"):
            self.skipTest("squashfs-tools is not installed")
        sq = os.path.join(self.tmp.name, "image.squashfs")
        subprocess.check_call(["mksquashfs", self.appdir, sq, "-noappend", "-quiet"])
        # A 64-bit ELF header whose section table ends where the squashfs starts.
        # This machine cannot execute it. The guard must read the image anyway.
        offset = 128
        runtime = bytearray(offset)
        runtime[0:4] = b"\x7fELF"
        runtime[4] = 2
        runtime[5] = 1
        struct.pack_into("<Q", runtime, 0x28, offset - 64)
        struct.pack_into("<HHH", runtime, 0x3A, 64, 1, 0)
        image = os.path.join(self.tmp.name, "foreign.AppImage")
        with open(sq, "rb") as src, open(image, "wb") as out:
            out.write(runtime)
            out.write(src.read())
        os.chmod(image, 0o644)
        problems, count = guard.scan(image)
        self.assertEqual([p for p in problems if "license" in p], [])
        self.assertGreater(count, 0)

    def test_guard_reports_an_appimage_that_does_not_extract(self):
        image = os.path.join(self.tmp.name, "bad.AppImage")
        with open(image, "wb") as f:
            f.write(b"not an appimage")
        os.chmod(image, 0o755)
        problems, count = guard.scan(image)
        self.assertEqual(count, 0)
        self.assertEqual(len(problems), 1, problems)
        self.assertIn("could not extract", problems[0])

    def test_the_readme_lists_every_text(self):
        with open(os.path.join(appimage.RUNTIME_LICENSES, "AppImage-runtime-README.txt")) as f:
            readme = f.read()
        listed = set(re.findall(r"AppImage-runtime-[A-Za-z0-9.-]+\.txt", readme))
        self.assertEqual(listed, set(appimage.runtime_license_files()) - {"AppImage-runtime-README.txt"})
        self.assertIn(appimage.RUNTIME_COMMIT, readme)


if __name__ == "__main__":
    unittest.main()
