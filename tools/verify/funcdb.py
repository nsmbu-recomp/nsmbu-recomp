"""Index of the recompiled functions in build/gen-verify.

The generated files are code_N.c. Each function is `void f_XXXXXXXX(Cpu* c)`.
A hooked function keeps the game body as f_XXXXXXXX_orig. The index prefers that body.
"""
import os
import pickle
import re

FUNC_RE = re.compile(r"^void (f_[0-9A-F]{8}(?:_orig)?)\(Cpu\* __restrict c\) \{$")

# Decomp // Address: markers that begin after a stray insn merged into the prior recomp slot.
VERIFY_GEN_REMAP = {
    0x024B5B84: (0x024B5B80, 1),
    0x024B6320: (0x024B631C, 2),
}


def _skip_leading_stmts(body, count):
    if count <= 0:
        return body
    lines = body.splitlines(keepends=True)
    out = []
    skipped = 0
    past_brace = False
    for line in lines:
        if not past_brace:
            out.append(line)
            if line.rstrip().endswith("{"):
                past_brace = True
            continue
        if skipped < count and line.strip():
            skipped += 1
            continue
        out.append(line)
    return "".join(out)


def _remap_body(body, gen_addr, addr, skip_stmts):
    body = _skip_leading_stmts(body, skip_stmts)
    body = re.sub(
        r"^void f_%08X\(" % gen_addr,
        "void f_%08X(" % addr,
        body,
        count=1,
        flags=re.M,
    )
    body = body.replace(
        "PPC_ENTER(0x%08Xu)" % gen_addr,
        "PPC_ENTER(0x%08Xu)" % addr,
        1,
    )
    return body


class GenIndex:
    def __init__(self, gen_dir):
        self.gen_dir = gen_dir
        cache = os.path.join(os.path.dirname(gen_dir), "verify", "genindex.pkl")
        files = [f for f in os.listdir(gen_dir) if re.match(r"code_\d+\.c$", f)]
        if not files:
            raise SystemExit("funcdb: %s has no code_N.c files" % gen_dir)
        stamp = max(os.path.getmtime(os.path.join(gen_dir, f)) for f in files)
        if os.path.exists(cache) and os.path.getmtime(cache) > stamp:
            self.loc = pickle.load(open(cache, "rb"))
        else:
            self.loc = {}
            for fn in sorted(files):
                path = os.path.join(gen_dir, fn)
                with open(path) as f:
                    off = 0
                    start = None
                    name = None
                    for line in f:
                        m = FUNC_RE.match(line.rstrip("\n"))
                        if m:
                            start, name = off, m.group(1)
                        elif line == "}\n" and start is not None:
                            addr = int(name[2:10], 16)
                            orig = name.endswith("_orig")
                            if orig or addr not in self.loc:
                                self.loc[addr] = (fn, start, off + len(line), orig)
                            start = None
                        off += len(line)
            os.makedirs(os.path.dirname(cache), exist_ok=True)
            pickle.dump(self.loc, open(cache, "wb"))

    def has(self, addr):
        gen_addr, _skip = VERIFY_GEN_REMAP.get(addr, (addr, 0))
        return gen_addr in self.loc

    def text(self, addr):
        gen_addr, skip = VERIFY_GEN_REMAP.get(addr, (addr, 0))
        fn, a, b, _orig = self.loc[gen_addr]
        with open(os.path.join(self.gen_dir, fn)) as f:
            f.seek(a)
            body = f.read(b - a)
        if gen_addr != addr:
            body = _remap_body(body, gen_addr, addr, skip)
        return body
