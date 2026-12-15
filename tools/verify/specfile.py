"""Expand tools/verify/units/*.txt includes (subset of WWHD specfile.py).

`include PATH` inserts lines from tools/verify/units/PATH at that point, recursively.
Cycles and missing files raise SystemExit.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
UNITS = os.path.join(HERE, "units")


def expanded_lines(path, stack=None):
    stack = stack or []
    path = os.path.abspath(path)
    if path in stack:
        raise SystemExit("spec include cycle: %s" % path)
    if not os.path.isfile(path):
        raise SystemExit("spec include not found: %s" % path)
    stack = stack + [path]
    out = []
    for raw in open(path, encoding="utf-8", errors="replace"):
        line = raw.rstrip("\n")
        part = line.split("#", 1)[0].strip()
        if not part:
            out.append(line)
            continue
        bits = part.split()
        if bits[0] == "include" and len(bits) >= 2:
            child = os.path.join(UNITS, bits[1])
            for sub in expanded_lines(child, stack):
                out.append(sub)
            continue
        out.append(line)
    return out


def write_expanded(unit_name, dest):
    src = os.path.join(UNITS, unit_name + ".txt")
    os.makedirs(os.path.dirname(dest) or ".", exist_ok=True)
    text = "\n".join(expanded_lines(src)) + "\n"
    open(dest, "w", encoding="utf-8").write(text)


if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("usage: specfile.py UNIT [OUT]")
        raise SystemExit(2)
    unit = sys.argv[1]
    if len(sys.argv) > 2:
        write_expanded(unit, sys.argv[2])
    else:
        for line in expanded_lines(os.path.join(UNITS, unit + ".txt")):
            print(line)