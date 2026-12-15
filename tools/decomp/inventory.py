#!/usr/bin/env python3
"""Print decomp build inventory: src files, drop list, hook slots.

usage: inventory.py [--root vendor/decomp] [--drop tools/decomp_build/drop.txt]
"""
import argparse
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))


def count_cpp(root):
    src = os.path.join(root, "src")
    n = 0
    for d, _, files in os.walk(src):
        for f in files:
            if f.endswith(".cpp"):
                n += 1
    return n


def count_drop(drop_path, root):
    if not os.path.isfile(drop_path):
        return 0
    n = 0
    with open(drop_path, encoding="utf-8", errors="replace") as handle:
        for line in handle:
            line = line.split("#", 1)[0].strip()
            if line.endswith(".cpp"):
                n += 1
    return n


def gen_counts(out_dir, root, drop_path):
    gen = os.path.join(ROOT, "tools", "decomp_build", "gen.py")
    cmd = [sys.executable, gen, "--out", out_dir, "--root", root]
    if drop_path:
        cmd += ["--drop", drop_path]
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(r.stderr or r.stdout)
    slots = 0
    hooks = os.path.join(out_dir, "decomp_hooks.txt")
    if os.path.isfile(hooks):
        slots = sum(1 for line in open(hooks) if line.strip())
    skipped = 0
    skip_path = os.path.join(out_dir, "skipped.txt")
    if os.path.isfile(skip_path):
        skipped = sum(1 for line in open(skip_path) if line.strip())
    return slots, skipped, r.stdout.strip()


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--root", default=os.path.join(ROOT, "vendor", "decomp"))
    ap.add_argument(
        "--drop",
        default=os.path.join(ROOT, "tools", "decomp_build", "drop.txt"),
    )
    args = ap.parse_args()
    cpp_total = count_cpp(args.root)
    dropped = count_drop(args.drop, args.root)
    with tempfile.TemporaryDirectory() as tmp:
        slots, skipped, gen_line = gen_counts(tmp, args.root, args.drop)
    compiling = cpp_total - dropped
    print("decomp root     ", args.root)
    print("src .cpp files  ", cpp_total)
    print("drop.txt entries", dropped)
    print("would compile   ", compiling)
    print("hook slots      ", slots)
    print("gen skipped     ", skipped)
    print(gen_line)


if __name__ == "__main__":
    main()