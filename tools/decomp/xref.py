"""Cross references in red-pro2.rpx: strings and data each function references.

Adapted from ZeldaWWHDRecomp/decomp/tools/decomp/xref.py.
Uses recomp/analyze.Program for function boundaries and tools/rpx relocations.
"""
import bisect
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "recomp"))
sys.path.insert(0, os.path.join(ROOT, "tools", "rpx"))
from analyze import Program  # noqa: E402
from rpx import R_PPC_ADDR16_LO  # noqa: E402


def default_rpx():
    active_path = os.path.join(ROOT, "game", "active")
    if os.path.isfile(active_path):
        active = open(active_path).read().strip()
        return os.path.join(ROOT, "game", active, "code", "red-pro2.rpx")
    return os.path.join(ROOT, "game", "usa-1.3.0", "code", "red-pro2.rpx")


class Xref:
    def __init__(self, rpx_path):
        self.p = p = Program(rpx_path)
        self.funcs = p.discover()
        r = p.rpx
        self.ro = r.by_name[".rodata"]
        self.da = r.by_name[".data"]
        self.refs = {}
        for sec, addr, typ, sym, add in r.relocs:
            if sym.import_lib or sec.name != ".text" or typ != R_PPC_ADDR16_LO:
                continue
            tgt = (sym.value + add) & 0xFFFFFFFF
            self.refs.setdefault(self.func_of(addr), []).append((addr, tgt))
        for v in self.refs.values():
            v.sort()

    def func_of(self, addr):
        i = bisect.bisect_right(self.funcs, addr) - 1
        return self.funcs[i] if i >= 0 else None

    def cstr(self, addr):
        for s in (self.ro, self.da):
            if s.addr <= addr < s.addr + s.size:
                d = s.data
                o = addr - s.addr
                e = d.find(b"\0", o)
                raw = d[o : e if e >= 0 else o + 200]
                if len(raw) >= 2 and all(0x20 <= b < 0x7F or b in (9, 10) for b in raw):
                    return raw.decode()
                if len(raw) >= 2:
                    try:
                        return raw.decode("shift_jis")
                    except UnicodeDecodeError:
                        return None
        return None

    def floats(self, func):
        import struct

        out = []
        for site, tgt in self.refs.get(func, []):
            w = self.p.word(site & ~3)
            op = w >> 26
            if op not in (48, 50):
                continue
            for s in (self.ro, self.da):
                if s.addr <= tgt < s.addr + s.size - 8:
                    o = tgt - s.addr
                    v = struct.unpack_from(">f" if op == 48 else ">d", s.data, o)[0]
                    out.append(v)
        return out

    def strings(self, func):
        out = []
        for site, tgt in self.refs.get(func, []):
            s = self.cstr(tgt)
            if s is not None:
                out.append((site, tgt, s))
        return out


if __name__ == "__main__":
    path = sys.argv[1] if len(sys.argv) > 1 else default_rpx()
    if not os.path.isfile(path):
        sys.exit("xref: RPX not found: %s" % path)
    x = Xref(path)
    n = sum(1 for f in x.funcs if x.strings(f))
    print("rpx", path)
    print("functions", len(x.funcs), "with string refs", n)
    for f in x.funcs:
        ss = x.strings(f)
        if any(s.endswith(".cpp") for _, _, s in ss):
            print("%08X" % f, [s for _, _, s in ss][:8])
            break