#!/usr/bin/env python3
"""Print the longest relative path under a directory, using forward slashes."""
import os
import sys


def deepest(root):
    best = ""
    for dirpath, dirnames, filenames in os.walk(root):
        for name in dirnames + filenames:
            rel = os.path.relpath(os.path.join(dirpath, name), root).replace(os.sep, "/")
            if len(rel) > len(best):
                best = rel
    if not best:
        raise SystemExit("no files under %s" % root)
    return best


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("usage: deepest_path.py DIR")
    print(deepest(sys.argv[1]))
