import os
import re
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
WORKFLOW = (ROOT / ".github/workflows/release.yml").read_text()
LINUX_PUSH = (ROOT / ".github/workflows/linux.yml").read_text()
HOOK = (ROOT / ".githooks/pre_push.py").read_text()


def job(name):
    match = re.search(r"^  %s:\n(.*?)(?=^  [a-z][a-z0-9_-]*:\n|\Z)" % re.escape(name), WORKFLOW, re.S | re.M)
    if not match:
        raise AssertionError("no %s job in release.yml" % name)
    return match.group(1)


class ReleaseGuards(unittest.TestCase):
    def test_gradle_setup_does_not_recheck_fetched_wrappers(self):
        android = job("android")
        self.assertIn("gradle/actions/wrapper-validation@v4", android)
        setup = android.split("gradle/actions/setup-gradle@v4", 1)[1][:500]
        self.assertIn("validate-wrappers: false", setup)

    def test_linux_apt_cache_keeps_smoke_packages_off_the_compile(self):
        linux = job("linux")
        self.assertIn("Cache apt packages", linux)
        self.assertIn("release-linux-apt-${{ matrix.arch }}-", linux)
        install = linux.split("- name: Install dependencies", 1)[1].split("- name:", 1)[0]
        packages = install.split("sudo apt-get install", 1)[1]
        smoke = linux.split("- name: Renderer smoke test", 1)[1].split("- uses:", 1)[0]
        self.assertIn('Acquire::http::Timeout "15"', install)
        self.assertIn("archive.ubuntu.com", install)
        self.assertIn('"$ARCH" == x86_64', install)
        self.assertNotIn("mesa-vulkan-drivers", packages)
        self.assertNotIn("xvfb", packages)
        self.assertIn("mesa-vulkan-drivers", smoke)
        self.assertIn("xvfb", smoke)
        push = LINUX_PUSH.split("- name: Install dependencies", 1)[1].split("- name:", 1)[0]
        self.assertIn('Acquire::http::Timeout "15"', push)
        self.assertIn("archive.ubuntu.com", push)

    def test_windows_caches_llvm_mingw_and_launches_ccache(self):
        windows = job("windows")
        self.assertIn("Cache the llvm-mingw toolchain", windows)
        self.assertIn("hashFiles('installer/toolchains.json')", windows)
        toolchain = windows.split("Pinned llvm-mingw toolchain", 1)[1].split("- name:", 1)[0]
        build = windows.split("with llvm-mingw against placeholder guest code", 1)[1].split("- name:", 1)[0]
        self.assertIn("python tools/release/ccache_arch.py", toolchain)
        self.assertNotIn("!= arm64", build)
        self.assertIn('-DCMAKE_C_COMPILER_LAUNCHER="$CCACHE"', build)
        self.assertIn('-DCMAKE_CXX_COMPILER_LAUNCHER="$CCACHE"', build)
        self.assertEqual(build.count("COMPILER_LAUNCHER"), 2)

    def test_windows_deep_folder_check_reads_the_cached_compiler(self):
        windows = job("windows")
        results = windows.split("Installer self-test in a deep folder, results", 1)[1].split("- uses:", 1)[0]
        self.assertNotIn("llvm-mingw.zip", results)
        self.assertNotIn("ZipFile", results)
        self.assertIn("tools/release/deepest_path.py", results)
        self.assertIn("LLVM_MINGW", results)
        script = ROOT / "tools/release/deepest_path.py"
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            deep = root / "llvm-mingw-x" / "lib" / "clang" / "a-very-long-name.h"
            deep.parent.mkdir(parents=True)
            deep.write_text("x")
            (root / "short.txt").write_text("y")
            got = subprocess.check_output([sys.executable, str(script), directory], text=True)
        self.assertEqual(got.strip(), "llvm-mingw-x/lib/clang/a-very-long-name.h")

    def test_ccache_zip_matches_the_cmake_pe_machine(self):
        script = ROOT / "tools/release/ccache_arch.py"
        self.assertIn("ccache_arch.py", WORKFLOW)
        source = script.read_text()
        for machine, arch in ((0x8664, "x86_64"), (0xAA64, "aarch64")):
            with tempfile.TemporaryDirectory() as directory:
                cmake = Path(directory) / "cmake"
                dos = bytearray(64)
                dos[0:2] = b"MZ"
                dos[0x3C:0x40] = struct.pack("<I", 64)
                cmake.write_bytes(bytes(dos) + b"PE\0\0" + struct.pack("<H", machine))
                cmake.chmod(0o755)
                env = os.environ.copy()
                env["PATH"] = directory + os.pathsep + env.get("PATH", "")
                got = subprocess.check_output([sys.executable, "-c", source], env=env, text=True)
            self.assertEqual(got.strip(), arch)
        with tempfile.TemporaryDirectory() as directory:
            cmake = Path(directory) / "cmake"
            dos = bytearray(64)
            dos[0:2] = b"MZ"
            dos[0x3C:0x40] = struct.pack("<I", 64)
            cmake.write_bytes(bytes(dos) + b"PE\0\0" + struct.pack("<H", 0x14C))
            cmake.chmod(0o755)
            env = os.environ.copy()
            env["PATH"] = directory + os.pathsep + env.get("PATH", "")
            failed = subprocess.run([sys.executable, "-c", source], env=env, capture_output=True, text=True)
        self.assertNotEqual(failed.returncode, 0)
        self.assertIn("not x86_64 or arm64", failed.stderr)

    def test_linux_release_compiles_with_zig(self):
        linux = job("linux")
        self.assertIn('-DCMAKE_C_COMPILER="$ZBIN/zcc"', linux)
        self.assertIn('-DCMAKE_CXX_COMPILER="$ZBIN/zcxx"', linux)

    def test_pre_push_runs_the_release_gates(self):
        self.assertIn("test_release_guards.py", HOOK)
        self.assertIn("zig_gate.py", HOOK)
        android = HOOK.find("android setup unit tests")
        zig = HOOK.find("zig_gate.py")
        self.assertGreater(android, -1)
        self.assertLess(android, zig)

    def test_named_test_release_can_limit_platforms(self):
        version = job("version")
        self.assertIn("platforms:", WORKFLOW)
        self.assertIn("tools/release/platforms.py", version)
        self.assertIn("write_platforms \"${PLATFORMS:-all}\"", version)
        for name in ("macos", "linux", "windows", "android"):
            self.assertIn("needs.version.outputs.%s == 'true'" % name, job(name))
        starter = (ROOT / ".github/workflows/test-release.yml").read_text()
        self.assertIn('-f platforms="$PLATFORMS"', starter)
        self.assertIn("GH_REPO: ${{ github.repository }}", starter)
        result = subprocess.run(
            [sys.executable, str(ROOT / "tools/release/test_platforms.py")],
            cwd=ROOT,
            check=False,
            capture_output=True,
            text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr + result.stdout)


if __name__ == "__main__":
    unittest.main()
