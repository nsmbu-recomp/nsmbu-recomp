"""Index decomp sources: function boundaries and assert sites.

Adapted from ZeldaWWHDRecomp/decomp/tools/decomp/decomp_index.py.
Function boundaries come from a brace scan with comments and string literals masked.
"""
import os
import re
import sys

ASSERT_RE = re.compile(
    r"\b("
    r"SEAD_ASSERT(?:_MSG|_STOP|_DEBUG)?|"
    r"JUT_ASSERT(?:_MSG|_DEBUG)?|JUT_CONFIRM|"
    r"NW_ASSERT(?:_MSG)?|"
    r"SD_ASSERT(?:_MSG)?"
    r")\s*\("
)
CONTROL = {"if", "for", "while", "switch", "catch", "return", "sizeof", "do", "else"}

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
DEFAULT_DECOMP = os.path.join(ROOT, "decomp")


def mask(src):
    """Blank out comments and string/char literals (same length, newlines kept)."""
    out = list(src)
    i, n = 0, len(src)
    while i < n:
        if src.startswith("//", i):
            j = src.find("\n", i)
            j = n if j < 0 else j
            for k in range(i, j):
                out[k] = " "
            i = j
        elif src.startswith("/*", i):
            j = src.find("*/", i + 2)
            j = n if j < 0 else j + 2
            for k in range(i, j):
                if out[k] != "\n":
                    out[k] = " "
            i = j
        elif src[i] in "\"'":
            q = src[i]
            j = i + 1
            while j < n and src[j] != q:
                j += 2 if src[j] == "\\" else 1
            for k in range(i + 1, min(j, n)):
                if out[k] != "\n":
                    out[k] = " "
            i = j + 1
        else:
            i += 1
    return "".join(out)


def func_name(header):
    """'static void cBgS::Regist(cBgW* p) const' -> 'cBgS::Regist' (None if not a function)."""
    h = header.strip()
    p = h.find("(")
    if p <= 0 or ")" not in h[p:]:
        return None
    pre = h[:p].rstrip()
    m = re.search(
        r"((?:[A-Za-z_]\w*(?:<[^<>]*>)?::)*(?:~?[A-Za-z_]\w*|operator\s*\S+))$",
        pre,
    )
    if not m:
        return None
    name = m.group(1)
    if name.split("::")[-1] in CONTROL or pre.split()[0] in (
        "struct",
        "class",
        "namespace",
        "enum",
        "union",
    ):
        return None
    return name


def norm_cond(c):
    """Canonical assert condition text."""
    c = re.sub(r"\s+", "", c)
    c = re.sub(
        r"__generic\((.*?),,,__isnand,__isnanf,__isnanl,,,\)\(\1\)",
        r"isnan(\1)",
        c,
    )
    c = re.sub(r"\bNULL\b", "0", c)
    c = re.sub(r"\bFALSE\b", "0", c)
    c = re.sub(r"\bTRUE\b", "1", c)
    c = c.replace("(0)", "0")
    return c


def split_args(s):
    out, depth, cur = [], 0, ""
    for c in s:
        if c in "([{":
            depth += 1
        elif c in ")]}":
            depth -= 1
        if c == "," and depth == 0:
            out.append(cur.strip())
            cur = ""
        else:
            cur += c
    out.append(cur.strip())
    return out


def scan(path):
    raw = open(path, encoding="utf-8", errors="replace").read()
    src = mask(raw)
    funcs = []
    stack = []
    last = 0
    for i, c in enumerate(src):
        if c == "{":
            name = None
            if not any(stack):
                name = func_name(src[last:i].replace("\n", " "))
            stack.append((name, i))
            last = i + 1
        elif c == "}":
            if stack:
                name, start = stack.pop()
                if name:
                    funcs.append((name, start, i))
            last = i + 1
        elif c == ";":
            last = i + 1
    asserts = []
    for m in ASSERT_RE.finditer(src):
        j, depth = m.end(), 1
        while j < len(raw) and depth:
            depth += {"(": 1, ")": -1}.get(raw[j], 0)
            j += 1
        args = split_args(raw[m.end() : j - 1])
        if len(args) < 2:
            continue
        try:
            line = int(args[0], 0)
        except ValueError:
            line = None
        cond = norm_cond(args[1])
        owner = None
        for name, a, b in funcs:
            if a <= m.start() <= b:
                owner = name
        asserts.append((line, cond, owner))
    return funcs, asserts


def index(root):
    out = {}
    nfiles = 0
    src_root = os.path.join(root, "src")
    if not os.path.isdir(src_root):
        return out, 0
    for d, _, files in os.walk(src_root):
        for f in files:
            if not f.endswith((".cpp", ".h", ".inc")):
                continue
            nfiles += 1
            _, asserts = scan(os.path.join(d, f))
            for line, cond, owner in asserts:
                if owner:
                    out.setdefault((f, cond), set()).add((owner, line))
    return out, nfiles


if __name__ == "__main__":
    root = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_DECOMP
    idx, n = index(root)
    owners = {o for v in idx.values() for o, _ in v}
    print("root", root)
    print("files", n, "assert keys", len(idx), "functions with asserts", len(owners))
    for k in list(idx)[:5]:
        print(k, idx[k])