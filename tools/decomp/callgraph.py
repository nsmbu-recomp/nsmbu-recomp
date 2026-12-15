"""Spread symbolic names through a call graph using decomp source and RPX bl order.

Adapted from ZeldaWWHDRecomp/decomp/tools/decomp/callgraph.py.
Starts from functions that already have // Address comments in vendor/decomp.
"""
import bisect
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
if HERE not in sys.path:
    sys.path.insert(0, HERE)

from decomp_index import mask, scan  # noqa: E402
from xref import Xref, default_rpx  # noqa: E402

KEYWORDS = {
    "if",
    "for",
    "while",
    "switch",
    "return",
    "sizeof",
    "do",
    "else",
    "case",
    "new",
    "delete",
    "static_cast",
    "reinterpret_cast",
    "const_cast",
    "dynamic_cast",
    "defined",
    "offsetof",
}
CALL_RE = re.compile(
    r"(?:(->|\.)\s*)?([A-Za-z_]\w*(?:::[A-Za-z_~]\w*)*)\s*\("
)
LINE_ADDR_RE = re.compile(r"^\s*// Address: 0x([0-9A-Fa-f]{8})\b")
SIG_TAIL_RE = re.compile(
    r"^(?:(.*)\s+)?([A-Za-z_~][\w:~]*)\s*\((.*)\)\s*(?:const)?\s*$", re.S
)


def decomp_calls(decomp_root):
    """(file, function) -> ordered list of callee names as written."""
    out = {}
    src_root = os.path.join(decomp_root, "src")
    for d, _, files in os.walk(src_root):
        for f in files:
            if not f.endswith(".cpp"):
                continue
            path = os.path.join(d, f)
            funcs, _ = scan(path)
            text = mask(open(path, encoding="utf-8", errors="replace").read())
            for name, a, b in funcs:
                calls = []
                for m in CALL_RE.finditer(text, a + 1, b):
                    callee = m.group(2)
                    if callee in KEYWORDS or callee.isupper():
                        continue
                    calls.append(callee.split("::")[-1] if m.group(1) else callee)
                out[(f, name)] = calls
    return out


def rpx_calls(x, f):
    """bl targets of RPX function f in order (internal functions only)."""
    p = x.p
    i = x.funcs.index(f) if not hasattr(x, "_pos") else x._pos[f]
    end = x.funcs[i + 1] if i + 1 < len(x.funcs) else p.text_hi
    out = []
    for a in range(f, end, 4):
        w = p.word(a)
        if (w >> 26) == 18 and (w & 1) and a not in p.import_calls and a not in p.undef_calls:
            t = (
                (w & 0x03FFFFFC)
                - (0x04000000 if w & 0x02000000 else 0)
                + (0 if w & 2 else a)
            ) & 0xFFFFFFFF
            if p.in_text(t):
                out.append(t)
    return out


def named_from_decomp(decomp_root):
    """RPX address -> (symbol, file) from // Address lines with a body."""
    out = {}
    src_root = os.path.join(decomp_root, "src")
    for d, _, files in os.walk(src_root):
        for f in files:
            if not f.endswith(".cpp"):
                continue
            path = os.path.join(d, f)
            lines = open(path, encoding="utf-8", errors="replace").read().splitlines()
            i = 0
            while i < len(lines):
                m = LINE_ADDR_RE.match(lines[i])
                if not m:
                    i += 1
                    continue
                addr = int(m.group(1), 16)
                buf, j = [], i + 1
                while j < len(lines):
                    s = lines[j].strip()
                    if not s or s.startswith("//") or s.startswith("/*") or s.startswith("*"):
                        j += 1
                        continue
                    buf.append(s)
                    if "{" in s or ";" in s:
                        break
                    j += 1
                text = " ".join(buf)
                i = j + 1
                if "{" not in text or ";" in text.split("{", 1)[0]:
                    continue
                head = text.split("{", 1)[0].strip()
                sig = SIG_TAIL_RE.match(head)
                if not sig:
                    continue
                name = sig.group(2).strip()
                out[addr] = (name, f)
    return out


def spread(x, decomp_root, named):
    """named: address -> (decomp name, file). Returns new {address: (name, file)}."""
    x._pos = {f: i for i, f in enumerate(x.funcs)}
    calls = decomp_calls(decomp_root)
    by_file = {}
    for f, name in calls:
        by_file.setdefault(f, {}).setdefault(name.split("::")[-1], []).append(name)
        by_file[f].setdefault(name, []).append(name)
    taken = {(fl, n) for n, fl in named.values()}
    new = {}
    changed = True
    while changed:
        changed = False
        cur = dict(named)
        cur.update(new)
        for f, (name, file) in list(cur.items()):
            dcalls = calls.get((file, name.split(" (inlines")[0]))
            if not dcalls:
                continue
            local = by_file.get(file, {})
            dres = []
            for c in dcalls:
                full = local.get(c)
                if full and len(set(full)) == 1:
                    dres.append(full[0])
            dun = [c for c in dict.fromkeys(dres) if (file, c) not in taken]
            wun = [t for t in dict.fromkeys(rpx_calls(x, f)) if t not in cur]
            if len(dun) == 1 and len(wun) == 1:
                new[wun[0]] = (dun[0], file)
                taken.add((file, dun[0]))
                changed = True
    return new


if __name__ == "__main__":
    decomp = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "vendor", "decomp")
    rpx = sys.argv[2] if len(sys.argv) > 2 else default_rpx()
    if not os.path.isfile(rpx):
        sys.exit("callgraph: RPX not found: %s" % rpx)
    x = Xref(rpx)
    seed = named_from_decomp(decomp)
    extra = spread(x, decomp, seed)
    print("seed names", len(seed), "spread", len(extra))
    for addr in sorted(extra)[:20]:
        print("%08X" % addr, extra[addr])