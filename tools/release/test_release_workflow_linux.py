import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
WORKFLOW = (ROOT / ".github/workflows/release.yml").read_text()


def job(name):
    match = re.search(r"^  %s:\n(.*?)(?=^  [a-z][a-z0-9_-]*:\n|\Z)" % re.escape(name), WORKFLOW, re.S | re.M)
    if not match:
        raise AssertionError("no %s job in release.yml" % name)
    return match.group(1)


class ReleaseWorkflowLinux(unittest.TestCase):
    def test_linux_installs_sdl3_from_ci_assets(self):
        linux = job("linux")
        self.assertIn('tools/release/sdl3.py install --platform "linux-$ARCH"', linux)
        self.assertIn("$HOME/sdl3/LICENSE.txt", linux)
        self.assertNotIn("cmake -S SDL3", linux)
        self.assertNotIn("path: ~/sdl3", linux)

    def test_named_test_release_replaces_only_its_own_tag(self):
        publish = job("publish")
        self.assertIn("test_name:", WORKFLOW)
        self.assertIn('gh release delete "$TEST_TAG" --cleanup-tag --yes', publish)
        self.assertIn("--prerelease --latest=false", publish)
        self.assertIn('notes.py README.md "$VERSION" --test "$TEST_TAG"', publish)
        self.assertIn("gh release delete devel-build --cleanup-tag --yes", publish)

    def test_publish_runs_after_partial_platform_failure(self):
        publish = job("publish")
        self.assertIn("always()", publish)
        self.assertIn("needs.version.result == 'success'", publish)
        self.assertIn("no platform produced release artifacts", publish)
        self.assertIn('shopt -s nullglob', publish)

    def test_nightly_schedule_dispatches_devel_build_from_version_job(self):
        version = job("version")
        self.assertNotIn("if: github.event_name != 'schedule'", version)
        self.assertIn('[[ "$GITHUB_EVENT_NAME" == schedule ]]', version)
        self.assertIn("gh workflow run release.yml --ref main -f devel_build=true", version)
        self.assertIn('echo "skip=true" >> "$GITHUB_OUTPUT"', version)
        for name in ("macos", "linux", "windows", "android"):
            self.assertIn(
                "if: needs.version.outputs.skip != 'true' && needs.version.outputs.%s == 'true'" % name,
                job(name),
                msg="job %s must skip the nightly schedule-only run" % name,
            )
        self.assertIn("needs.version.outputs.skip != 'true'", job("publish"))

    def test_named_test_release_can_limit_platforms(self):
        self.assertIn("platforms:", WORKFLOW)
        self.assertIn("tools/release/platforms.py", job("version"))
        self.assertIn("platforms applies only to a named test release", job("version"))
        test_release = (ROOT / ".github/workflows/test-release.yml").read_text()
        self.assertIn("platforms:", test_release)
        self.assertIn('-f platforms="$PLATFORMS"', test_release)
        self.assertIn("GH_REPO: ${{ github.repository }}", test_release)


if __name__ == "__main__":
    unittest.main()
