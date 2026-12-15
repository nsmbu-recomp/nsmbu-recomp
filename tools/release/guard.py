#!/usr/bin/env python3
"""Release guard: fails if a release artifact contains anything derived from the game or any key.

usage: guard.py [--allow-android-test-fixtures] ARTIFACT.zip|ARTIFACT.AppImage|DIR [...]

Release packages may contain only this project's runtime, tools and installer (plus third-party
licenses). This check rejects, by name and by content:
  - generated/recompiled game code (code_NNN.c, funcs.h with guest functions, table.c, imports.c,
    imports.json, report.txt from recomp), and real-looking generated code inside any file;
  - game files: *.rpx, *.rpl, *.wux, *.wud, disc keys (*.key), tickets/TMDs (title.tik, title.tmd),
    saves (cking*.sav, *.sav), anything under a game/ code/ content/ meta/ tree;
  - shader caches and head starts (shaders.bin, headstart.bin, template.bin, testcache.bin, *.metallib);
  - in every text file: a 32-hex-digit string (the shape of a Wii U key; SHA-256 sums are 64 digits
    and git hashes 40, which do not match).
Release packages may contain only this project's runtime, tools and installer (plus third-party
licenses). This check rejects, by name and by content:
  - generated/recompiled game code (code_NNN.c, funcs.h with guest functions, table.c, imports.c,
    imports.json, report.txt from recomp), and real-looking generated code inside any file;
  - game files: *.rpx, *.rpl, *.wux, *.wud, disc keys (*.key), tickets/TMDs (title.tik, title.tmd),
    saves (cking*.sav, *.sav), anything under a game/ code/ content/ meta/ tree;
  - shader caches and head starts (shaders.bin, headstart.bin, template.bin, testcache.bin, *.metallib);
  - in every text file: a 32-hex-digit string (the shape of a Wii U key; SHA-256 sums are 64 digits
    and git hashes 40, which do not match).
The Windows release's tools/python/ (the official embeddable Python) must hold exactly the files listed
in tools/release/python-windows-files.json (python-windows-arm64-files.json in a windows-arm64 release),
each with its listed SHA-256.
An AppImage tree (a folder with AppRun at its root, e.g. the extracted squashfs-root) must carry the
AppImage runtime's license texts (tools/release/appimage-runtime-licenses, copied by appimage.py)
unchanged in third-party-licenses/. A .AppImage file is extracted with --appimage-extract from
its absolute path, and that tree is checked. When this machine cannot run the file, unsquashfs
reads the squashfs image that follows the runtime.
Android Python source archives must not contain debug fixture registration or smoke
entry points. Only debug CI artifacts may opt in with --allow-android-test-fixtures.
Exit status 1 lists every problem.
"""
import hashlib
import io
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zipfile

BAD_NAME = [
    (re.compile(r"(^|/)code_\d+\.c$"), "generated game code"),
    (re.compile(r"(^|/)(table|imports)\.c$"), "generated game code tables"),
    (re.compile(r"(^|/)imports\.json$"), "generated import table"),
    (re.compile(r"(^|/)funcs\.h$"), "generated function list"),
    (re.compile(r"\.(rpx|rpl|wux|wud|iso|wua|rvz|gci)$", re.I), "game executable or disc image"),
    (re.compile(r"\.key$", re.I), "key file"),
    (re.compile(r"(^|/)title\.(tik|tmd|cert)$", re.I), "disc ticket/metadata"),
    (re.compile(r"\.sav$", re.I), "save file"),
    (re.compile(r"(^|/)(shaders|headstart|template|testcache|mycache)\.bin$", re.I), "shader cache"),
    (re.compile(r"\.metallib$", re.I), "compiled shader cache"),
    (re.compile(r"(^|/)(game|content|meta)/"), "game file tree"),
    (re.compile(r"(^|/)build/gen"), "recompiler output"),
    (re.compile(r"(^|/)(lib)?gamecode\.(a|lib)$"), "compiled game code"),
    (re.compile(r"(^|/)common\.key$", re.I), "Wii U common key"),
]
TEXT_EXT = {".py", ".txt", ".md", ".json", ".sh", ".command", ".bat", ".ps1", ".h", ".hpp", ".c", ".cpp", ".inl",
            ".cfg", ".ini", ".xml", ".plist", ".toml", ".yml", ".yaml", ".rsp", ""}
KEYLIKE = re.compile(rb"(?<![0-9A-Fa-f])[0-9A-Fa-f]{32}(?![0-9A-Fa-f])")

GEN_CODE = re.compile(rb"void f_[0-9A-F]{8}\(Cpu\* __restrict c\) \{\n")

PYTHON_FILES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "python-windows-files.json")
PYTHON_FILES_ARM64 = os.path.join(os.path.dirname(os.path.abspath(__file__)), "python-windows-arm64-files.json")
PYTHON_DIR = re.compile(r"(?:^|/)tools/python/(.+)$")

def python_files(path):
    """The file list of the embeddable Python this release must ship: the ARM64 one in a windows-arm64
    release (its name: NSMBU-<version>-windows-arm64[.zip])."""
    return PYTHON_FILES_ARM64 if "windows-arm64" in os.path.basename(os.path.normpath(path)) else PYTHON_FILES

def check_python(name, data, seen, problems, files=PYTHON_FILES):
    """tools/python/...: only the pinned embeddable Python's own files, unmodified. Returns True when it was one."""
    m = PYTHON_DIR.search(name.replace("\\", "/"))
    if not m:
        return False
    with open(files) as f:
        expected = json.load(f)["files"]
    rel = m.group(1)
    if rel not in expected:
        problems.append("%s: not a file of the pinned embeddable Python" % name)
    elif hashlib.sha256(data).hexdigest() != expected[rel]:
        problems.append("%s: differs from the pinned embeddable Python" % name)
    seen.add(rel)
    return True

def check_entry(name, data, problems):
    n = name.replace("\\", "/")
    for rx, why in BAD_NAME:
        if rx.search(n):
            problems.append("%s: %s" % (name, why))
    ext = os.path.splitext(n)[1].lower()
    if ext in TEXT_EXT and b"\0" not in data[:8192]:
        for m in KEYLIKE.finditer(data):
            line = data.count(b"\n", 0, m.start()) + 1
            problems.append("%s:%d: 32-hex-digit string (key-like)" % (name, line))
    if GEN_CODE.search(data):
        problems.append("%s: contains recompiled game functions" % name)

ANDROID_TEST_FILES = {
    "tools/android/debug_fixture_build.py",
    "recomp/android_fixture.py",
    "tools/android/runtime_fixture.c",
}

RUNTIME_LICENSES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "appimage-runtime-licenses")

def check_appimage_licenses(path, problems):
    """An AppImage tree has the runtime's license texts, byte for byte (appimage.py add_runtime_licenses)."""
    names = sorted(f for f in os.listdir(RUNTIME_LICENSES) if f.startswith("AppImage-runtime-") and f.endswith(".txt"))
    if not names:
        problems.append("no AppImage runtime license texts in " + RUNTIME_LICENSES)
    for name in names:
        shipped = os.path.join(path, "third-party-licenses", name)
        if not os.path.isfile(shipped):
            problems.append("third-party-licenses/%s: the AppImage runtime's license text is missing" % name)
            continue
        with open(shipped, "rb") as a, open(os.path.join(RUNTIME_LICENSES, name), "rb") as b:
            if a.read() != b.read():
                problems.append("third-party-licenses/%s: differs from tools/release/appimage-runtime-licenses" % name)

def appimage_squashfs_offset(path):
    """Byte offset of the squashfs image after an AppImage runtime, or None.

    The runtime is a 64-bit ELF. appimagetool appends the image at the end of the section table
    (the same offset appimage.extract_runtime checks).
    """
    try:
        with open(path, "rb") as f:
            head = f.read(1 << 24)
    except OSError:
        return None
    if len(head) < 0x40 or head[:4] != b"\x7fELF" or head[4] != 2:
        return None
    endian = "<" if head[5] == 1 else ">"
    try:
        shoff, = struct.unpack_from(endian + "Q", head, 0x28)
        shentsize, shnum, _shstrndx = struct.unpack_from(endian + "HHH", head, 0x3A)
    except struct.error:
        return None
    end = shoff + shentsize * shnum
    if end < 0 or end + 4 > len(head):
        return None
    if head[end:end + 4] not in (b"hsqs", b"sqsh"):
        return None
    return end


def extract_appimage_unsquashfs(path, root):
    """Read the squashfs image without running the AppImage. None on success, else a short reason."""
    offset = appimage_squashfs_offset(path)
    if offset is None:
        return "no squashfs image after the runtime"
    tool = shutil.which("unsquashfs")
    if not tool:
        return "unsquashfs is not installed"
    if os.path.isdir(root):
        shutil.rmtree(root)
    result = subprocess.run(
        [tool, "-o", str(offset), "-d", root, "-f", path],
        capture_output=True,
        timeout=180,
    )
    if result.returncode != 0 or not os.path.isdir(root):
        err = (result.stderr or b"").decode("utf-8", "replace").strip().splitlines()
        return err[-1] if err else "exit %s" % result.returncode
    return None


def run_appimage_extract(path, tmp, root):
    """Run --appimage-extract. The path is absolute, so cwd can be the output directory.

    None on success, else a short reason. A missing execute bit is set first: a downloaded
    artifact often loses it.
    """
    try:
        os.chmod(path, os.stat(path).st_mode | 0o111)
    except OSError:
        pass
    try:
        result = subprocess.run(
            [path, "--appimage-extract"],
            cwd=tmp,
            capture_output=True,
            timeout=180,
        )
    except (OSError, subprocess.TimeoutExpired) as exc:
        return str(exc)
    if result.returncode == 0 and os.path.isdir(root):
        return None
    err = (result.stderr or b"").decode("utf-8", "replace").strip().splitlines()
    return err[-1] if err else "exit %s" % result.returncode


def scan_appimage_file(path, allow_android_test_fixtures):
    """A .AppImage file: extract it and check the squashfs-root tree.

    Publish passes a relative dist/*.AppImage and extraction runs in another directory, so the
    path is made absolute first. An AppImage for another architecture cannot be executed here;
    unsquashfs reads that file instead.
    """
    path = os.path.abspath(path)
    name = os.path.basename(path)
    with tempfile.TemporaryDirectory(prefix="nsmbu-appimage-") as tmp:
        root = os.path.join(tmp, "squashfs-root")
        detail = run_appimage_extract(path, tmp, root)
        if detail is not None:
            if os.path.isdir(root):
                shutil.rmtree(root)
            fallback = extract_appimage_unsquashfs(path, root)
            if fallback is not None:
                return ["%s: could not extract the AppImage (%s; %s)" % (name, detail, fallback)], 0
        return scan(root, allow_android_test_fixtures=allow_android_test_fixtures)

def scan(path, allow_android_test_fixtures=False):
    path = os.fspath(path)
    if os.path.isfile(path) and path.endswith(".AppImage"):
        return scan_appimage_file(path, allow_android_test_fixtures)
    problems, count, python = [], 0, set()
    files = python_files(path)

    def entry(name, data):
        check_python(name, data, python, problems, files)
        check_entry(name, data, problems)
        if name.replace("\\", "/").endswith("python-source.zip"):
            try:
                with zipfile.ZipFile(io.BytesIO(data)) as source:
                    forbidden = ANDROID_TEST_FILES.intersection(source.namelist())
                    if forbidden and not allow_android_test_fixtures:
                        problems.append("%s: debug-only Android resources: %s" % (name, ", ".join(sorted(forbidden))))
            except zipfile.BadZipFile:
                problems.append("%s: invalid Android Python source archive" % name)

    if os.path.isdir(path) and os.path.isfile(os.path.join(path, "AppRun")):
        check_appimage_licenses(path, problems)

    if os.path.isdir(path):
        for dp, _, fns in os.walk(path):
            for fn in fns:
                full = os.path.join(dp, fn)
                with open(full, "rb") as f:
                    entry(os.path.relpath(full, path), f.read())
                count += 1
    else:
        with zipfile.ZipFile(path) as z:
            for info in z.infolist():
                if info.is_dir():
                    continue
                entry(info.filename, z.read(info))
                count += 1
    if python:
        with open(files) as f:
            missing = sorted(set(json.load(f)["files"]) - python)
        if missing:
            problems.append("tools/python/ lacks files of the pinned embeddable Python: " + ", ".join(missing))
    return problems, count

def main():
    args = sys.argv[1:]
    allow_tests = "--allow-android-test-fixtures" in args
    if allow_tests:
        args.remove("--allow-android-test-fixtures")
    if not args:
        sys.exit(__doc__)
    bad = False
    for p in args:
        problems, count = scan(p, allow_android_test_fixtures=allow_tests)
        if problems:
            bad = True
            print("REJECTED %s (%d files):" % (p, count))
            for pr in problems:
                print("  " + pr)
        else:
            print("ok %s (%d files checked)" % (p, count))
    sys.exit(1 if bad else 0)

if __name__ == "__main__":
    main()
