#!/usr/bin/env python3
"""Pull upstream NSMBU decomp library sources into vendor/decomp vendored trees.

Examples:

  python3 tools/decomp/sync_upstream.py --list
  python3 tools/decomp/sync_upstream.py lib.Eft lib.sead game
  python3 tools/decomp/sync_upstream.py --dry-run --source fork lib.G3d

Commits are never created; review ``git status`` inside vendor/decomp after a sync.
"""

from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_DECOMP = ROOT / "vendor" / "decomp"
SOURCES_FILE = Path(__file__).resolve().parent / "sources.toml"

try:
    import tomllib
except ImportError:  # pragma: no cover
    import tomli as tomllib  # type: ignore[no-redef]

# Keys from sources.toml. "port" is the usual nsmbu-recomp update (no game src/).
PRESETS: dict[str, list[str]] = {
    "headers": ["headers"],
    "libs": [
        "lib.sead",
        "lib.ffl",
        "lib.G3d",
        "lib.Lyt",
        "lib.Snd",
        "lib.Sys",
        "lib.Eft",
        "lib_nintex",
    ],
    "game": ["game"],
    "port": ["headers"]
    + [
        "lib.sead",
        "lib.ffl",
        "lib.G3d",
        "lib.Lyt",
        "lib.Snd",
        "lib.Sys",
        "lib.Eft",
        "lib_nintex",
    ],
}

# Trees that only exist on Abood's remotes in sources.toml.
UPSTREAM_ONLY = frozenset({"lib_nintex"})


def load_sources() -> dict[str, Any]:
    with SOURCES_FILE.open("rb") as f:
        return tomllib.load(f)


def flatten_sources(raw: dict[str, Any]) -> dict[str, dict[str, Any]]:
    out: dict[str, dict[str, Any]] = {}

    def walk_lib(node: dict[str, Any], prefix: str) -> None:
        for name, spec in node.items():
            if not isinstance(spec, dict):
                continue
            if "root" in spec or "upstream" in spec or "fork" in spec:
                out[f"{prefix}.{name}"] = spec
            else:
                walk_lib(spec, f"{prefix}.{name}")

    for key, val in raw.items():
        if not isinstance(val, dict):
            continue
        if key in ("game", "headers") or key.startswith("lib_"):
            out[key] = val
        elif key == "lib":
            walk_lib(val, "lib")
    return out


def run(cmd: list[str], *, cwd: Path | None = None, check: bool = True) -> subprocess.CompletedProcess[str]:
    print("+", " ".join(cmd), file=sys.stderr)
    return subprocess.run(cmd, cwd=cwd, check=check, text=True)


def shallow_clone(repo: str, branch: str, dest: Path) -> None:
    if dest.exists():
        shutil.rmtree(dest)
    run(
        [
            "git",
            "clone",
            "--depth",
            "1",
            "--branch",
            branch,
            repo,
            str(dest),
        ]
    )


def rsync_tree(src: Path, dest: Path, *, dry_run: bool) -> None:
    dest.parent.mkdir(parents=True, exist_ok=True)
    cmd = [
        "rsync",
        "-a",
        "--delete",
        "--exclude",
        ".git",
        "--exclude",
        ".gitmodules",
        f"{src}/",
        f"{dest}/",
    ]
    if dry_run:
        cmd.insert(1, "--dry-run")
    run(cmd)


def resolve_remote(spec: dict[str, Any], source: str) -> tuple[str, str, str]:
    """Return (label, repo_url, branch)."""
    if source == "upstream":
        block = spec.get("upstream") or spec.get("abood")
        if not block:
            raise SystemExit(f"{spec.get('root', '?')}: no upstream repo in sources.toml")
    elif source == "fork":
        block = spec.get("fork")
        if not block:
            raise SystemExit(f"{spec.get('root', '?')}: no fork repo in sources.toml")
    elif source == "abood":
        block = spec.get("abood") or spec.get("upstream")
        if not block:
            raise SystemExit(f"{spec.get('root', '?')}: no abood/upstream repo in sources.toml")
    else:
        raise SystemExit(f"unknown --source {source!r}")
    repo = block["repo"]
    branch = block["branch"]
    return source, repo, branch


def sync_one(
    name: str,
    spec: dict[str, Any],
    decomp: Path,
    *,
    source: str,
    dry_run: bool,
    work: Path,
) -> None:
    label, repo, branch = resolve_remote(spec, source)
    print(f"\n== {name} ({label} {repo} @{branch}) ==", file=sys.stderr)

    clone_dir = work / name.replace(".", "_")
    if not dry_run:
        shallow_clone(repo, branch, clone_dir)
    else:
        print(f"dry-run: would clone {repo} branch {branch}", file=sys.stderr)
        return

    root_key = spec.get("root")
    if name == "game":
        for sub in spec.get("paths", ["src", "include"]):
            src = clone_dir / sub
            dest = decomp / sub
            if not src.is_dir():
                print(f"skip missing path in clone: {sub}", file=sys.stderr)
                continue
            rsync_tree(src, dest, dry_run=False)
        return

    if name == "headers":
        src = clone_dir
        dest = decomp / spec.get("root", "include")
        rsync_tree(src, dest, dry_run=False)
        return

    root = spec.get("root")
    if not root:
        raise SystemExit(f"{name}: missing root in sources.toml")
    src = clone_dir
    for sub in spec.get("paths", ["."]):
        if sub != ".":
            src = clone_dir / sub
    dest = decomp / root
    rsync_tree(src, dest, dry_run=False)

    nested = spec.get("nested") or []
    for item in nested:
        if "upstream" in item:
            n_label, n_repo, n_branch = resolve_remote({"upstream": item["upstream"]}, "upstream")
            n_clone = work / f"{name}_nested"
            shallow_clone(n_repo, n_branch, n_clone)
            n_src = n_clone
        else:
            rel_from = item.get("from", ".")
            n_src = clone_dir / rel_from if rel_from != "." else clone_dir
            if not n_src.is_dir() and name.startswith("lib.") and rel_from.startswith("lib/"):
                # Use an already-synced sibling tree in vendor/decomp (lib/Eft -> sead add-in).
                local = decomp / rel_from
                if local.is_dir():
                    n_src = local
        into = item["into"]
        n_dest = dest / into if not str(into).startswith("lib/") else decomp / into
        if not n_src.is_dir():
            print(f"skip nested sync; missing {n_src}", file=sys.stderr)
            continue
        rsync_tree(n_src, n_dest, dry_run=False)

    for copy_rel in spec.get("copy_into") or []:
        src_tree = decomp / root
        dest_tree = decomp / copy_rel
        rsync_tree(src_tree, dest_tree, dry_run=False)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "trees",
        nargs="*",
        help="source keys from sources.toml (e.g. lib.Eft headers). Omit when using --preset.",
    )
    parser.add_argument(
        "--preset",
        choices=sorted(PRESETS),
        help="sync a named bundle (port = headers + all vendored libs, not game src)",
    )
    parser.add_argument("--decomp", type=Path, default=DEFAULT_DECOMP)
    parser.add_argument(
        "--source",
        choices=("fork", "upstream", "abood"),
        default="fork",
        help="which remote to pull for trees that define fork/upstream (default: fork)",
    )
    parser.add_argument("--dry-run", action="store_true")
    parser.add_argument("--list", action="store_true", help="print configured tree names")
    args = parser.parse_args()

    catalog = flatten_sources(load_sources())
    if args.list:
        for key in sorted(catalog):
            spec = catalog[key]
            desc = spec.get("description", spec.get("root", ""))
            print(f"{key}\t{desc}")
        return 0

    if args.preset and args.trees:
        print("sync_upstream: pass either --preset or tree names, not both", file=sys.stderr)
        return 1
    if args.preset:
        names = PRESETS[args.preset]
    elif args.trees:
        names = args.trees
    else:
        names = PRESETS["port"]

    decomp = args.decomp.resolve()
    if not decomp.is_dir():
        print(f"sync_upstream: missing decomp dir {decomp}", file=sys.stderr)
        return 1

    with tempfile.TemporaryDirectory(prefix="nsmbu-decomp-sync-") as tmp:
        work = Path(tmp)
        for name in names:
            if name not in catalog:
                print(f"unknown tree {name!r}; --list for names", file=sys.stderr)
                return 1
            tree_source = args.source
            if name in UPSTREAM_ONLY:
                tree_source = "upstream"
            sync_one(
                name,
                catalog[name],
                decomp,
                source=tree_source,
                dry_run=args.dry_run,
                work=work,
            )

    if not args.dry_run:
        print(
            "\nSync finished. Review changes under vendor/decomp, run recomp/names.py if include/ moved, "
            "then commit inside vendor/decomp and bump the parent gitlink.",
            file=sys.stderr,
        )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())