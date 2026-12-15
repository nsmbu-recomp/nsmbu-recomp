#!/usr/bin/env python3
"""Replace git submodules under vendor/decomp/lib with ordinary tracked trees.

Run once from the nsmbu-recomp repo root after nested checkouts are populated:

  python3 tools/decomp/inline_vendor_libs.py

Commits only inside vendor/decomp. The parent repo still records vendor/decomp as one submodule.
"""

from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_DECOMP = ROOT / "vendor" / "decomp"

TOP_LIBS = (
    "lib/sead",
    "lib/ffl",
    "lib/G3d",
    "lib/Lyt",
    "lib/Snd",
    "lib/Sys",
    "lib/Eft",
)

SEAD_EFT = "lib/sead/packages/nw_ptcl/library/addins/Eft"
FFL_NINTEX = "lib/ffl/tools/ninTexUtils"


def run(cmd: list[str], *, cwd: Path, check: bool = True) -> subprocess.CompletedProcess[str]:
    print("+", " ".join(cmd), file=sys.stderr)
    return subprocess.run(cmd, cwd=cwd, check=check, text=True, capture_output=True)


def git_ok(decomp: Path) -> bool:
    r = run(["git", "rev-parse", "--is-inside-work-tree"], cwd=decomp, check=False)
    return r.returncode == 0 and r.stdout.strip() == "true"


def is_gitlink(decomp: Path, rel: str) -> bool:
    r = run(["git", "ls-files", "-s", rel], cwd=decomp, check=False)
    if r.returncode != 0 or not r.stdout.strip():
        return False
    mode = r.stdout.split()[0]
    return mode == "160000"


def export_submodule_tree(src: Path, dest: Path) -> None:
    if dest.exists():
        shutil.rmtree(dest)
    dest.parent.mkdir(parents=True, exist_ok=True)
    if not (src / ".git").exists() and not (src / ".git").is_file():
        shutil.copytree(src, dest, ignore=shutil.ignore_patterns(".git"))
        return
    proc = subprocess.run(
        ["git", "-C", str(src), "archive", "HEAD"],
        check=True,
        stdout=subprocess.PIPE,
    )
    dest.mkdir(parents=True)
    subprocess.run(
        ["tar", "-xf", "-", "-C", str(dest)],
        input=proc.stdout,
        check=True,
    )


def sync_plain_tree(src: Path, dest: Path) -> None:
    """Copy a checked-out tree into dest, dropping nested .git metadata."""
    if dest.exists():
        shutil.rmtree(dest)
    dest.parent.mkdir(parents=True, exist_ok=True)

    def ignore(_dir: str, names: list[str]) -> set[str]:
        return {n for n in names if n == ".git"}

    shutil.copytree(src, dest, ignore=ignore)


def deinit_submodule(decomp: Path, rel: str) -> None:
    run(["git", "submodule", "deinit", "-f", rel], cwd=decomp, check=False)
    git_dir = decomp / rel
    if git_dir.is_dir() or git_dir.is_symlink():
        shutil.rmtree(git_dir, ignore_errors=True)
    elif git_dir.exists():
        git_dir.unlink()


def remove_gitmodules(decomp: Path) -> None:
    for path in (
        decomp / ".gitmodules",
        decomp / "lib" / "sead" / ".gitmodules",
        decomp / "lib" / "ffl" / ".gitmodules",
    ):
        if path.is_file():
            path.unlink()
            run(["git", "rm", "-f", str(path.relative_to(decomp))], cwd=decomp, check=False)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--decomp",
        type=Path,
        default=DEFAULT_DECOMP,
        help="path to vendor/decomp (default: %(default)s)",
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="print actions without changing files",
    )
    args = parser.parse_args()
    decomp = args.decomp.resolve()
    if not git_ok(decomp):
        print(f"inline_vendor_libs: not a git work tree: {decomp}", file=sys.stderr)
        return 1

    missing = [p for p in TOP_LIBS if not (decomp / p).exists()]
    if missing:
        print(
            "inline_vendor_libs: populate nested submodules first:\n"
            "  git submodule update --init vendor/decomp\n"
            f"missing: {', '.join(missing)}",
            file=sys.stderr,
        )
        return 1

    if args.dry_run:
        for rel in TOP_LIBS:
            kind = "gitlink" if is_gitlink(decomp, rel) else "tree"
            print(f"would inline {rel} ({kind})")
        return 0

    staging = decomp / ".inline-vendor-staging"
    if staging.exists():
        shutil.rmtree(staging)
    staging.mkdir()

    exported: dict[str, Path] = {}
    for rel in TOP_LIBS:
        src = decomp / rel
        tmp = staging / rel.replace("/", "__")
        export_submodule_tree(src, tmp)
        exported[rel] = tmp

    # Nested trees: sead Eft add-in matches lib/Eft; ffl ships ninTexUtils in tools/.
    eft_src = exported["lib/Eft"]
    sync_plain_tree(eft_src, staging / "sead_eft")
    nintex_src = decomp / FFL_NINTEX
    if nintex_src.exists():
        sync_plain_tree(nintex_src, staging / "nintex")

    for rel in TOP_LIBS:
        if not is_gitlink(decomp, rel):
            print(f"skip {rel}: not a submodule gitlink", file=sys.stderr)
            continue
        run(["git", "rm", "-f", rel], cwd=decomp)
        deinit_submodule(decomp, rel)

    for rel, tmp in exported.items():
        dest = decomp / rel
        if dest.exists():
            shutil.rmtree(dest)
        shutil.move(str(tmp), str(dest))

    sead_eft_dest = decomp / SEAD_EFT
    if (staging / "sead_eft").exists():
        sync_plain_tree(staging / "sead_eft", sead_eft_dest)

    ffl_nintex_dest = decomp / FFL_NINTEX
    if (staging / "nintex").exists():
        sync_plain_tree(staging / "nintex", ffl_nintex_dest)

    shutil.rmtree(staging, ignore_errors=True)

    remove_gitmodules(decomp)

    for rel in (*TOP_LIBS, SEAD_EFT, FFL_NINTEX):
        p = decomp / rel
        git_meta = p / ".git"
        if git_meta.exists():
            if git_meta.is_dir():
                shutil.rmtree(git_meta)
            else:
                git_meta.unlink()

    run(["git", "add", "-A"], cwd=decomp)
    status = run(["git", "status", "--short"], cwd=decomp).stdout
    if not status.strip():
        print("inline_vendor_libs: nothing to commit (already inlined?)")
        return 0

    print(status)
    print(
        "\nStaged in vendor/decomp. Commit there, then bump the gitlink in the parent repo.",
        file=sys.stderr,
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())