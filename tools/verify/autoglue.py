#!/usr/bin/env python3
"""NSMBU Phase A autoglue: readable vendor/decomp source -> verify compile unit.

Opt-in: a trailing comment block starting with `/* NSMBU glue` (or `/* WWHD glue`).
Function markers stay `// Address: 0xXXXXXXXX` (mkunit still wraps the function under test).

Before compile, this tool rewrites the opted-in file into build/verify/<unit>/glue/:
  - `data NAME ADDR` / `data NAME ADDR guard GUARD`: file-scope or function-local statics
    become `decomp::object_at` / `decomp::local_static` views of guest memory
  - `str ADDR ["text"]`: matching string literals become `decomp::guest_cstr(ADDR)`
  - call sites `sub_XXXXXXXX(...)` become `decomp::call<Ret>(0xXXXXXXXX, ...)` so the
    harness records the nested guest call (same-file C++ calls break the call log)

usage: autoglue.py SRC [OUT]
"""
from __future__ import annotations

import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))

SCALARS = {
    "u8", "s8", "u16", "s16", "u32", "s32", "u64", "s64", "f32", "f64",
    "int", "bool", "char", "float", "double", "short", "long", "unsigned",
    "signed", "size_t", "uintptr_t", "uint8_t", "uint16_t", "uint32_t",
    "int8_t", "int16_t", "int32_t",
}

GLUE_HDR = re.compile(r"/\*\s*(?:NSMBU|WWHD)\s+glue(.*?)\*/", re.S)
ADDR_MARK = re.compile(r"^// Address:\s*0x([0-9A-Fa-f]{8})\s*$", re.M)
SUB_CALL = re.compile(r"\bsub_([0-9A-Fa-f]{8})\s*\(")
STR_LIT = re.compile(r'"(?:[^"\\]|\\.)*"')


class GlueError(Exception):
    pass


# ------------------------------------------------------------------ image
_image = None
_bss = None


def image():
    global _image
    if _image is None:
        path = os.path.join(ROOT, "build", "verify", "image.bin")
        if not os.path.isfile(path):
            raise GlueError("missing %s (run verify.py once to build it)" % path)
        d = open(path, "rb").read()
        regs, i = [], 0
        while i < len(d):
            a, n = struct.unpack_from("<II", d, i)
            i += 8
            regs.append((a, d[i:i + n]))
            i += n
        _image = regs
    return _image


def bss_ranges():
    """NOBITS (.bss) ranges from the active RPX; image.bin has file-backed bytes only."""
    global _bss
    if _bss is None:
        sys.path.insert(0, os.path.join(ROOT, "tools", "rpx"))
        from rpx import Rpx, SHT_NOBITS  # noqa: E402

        rpx = os.environ.get("NSMBU_RPX")
        if not rpx:
            active = open(os.path.join(ROOT, "game", "active")).read().strip()
            rpx = os.path.join(ROOT, "game", active, "code", "red-pro2.rpx")
        _bss = [(s.addr, s.file_size) for s in Rpx(rpx).sections
                if s.type == SHT_NOBITS and s.addr]
    return _bss


def img_read(a, n):
    for b, data in image():
        if b <= a and a + n <= b + len(data):
            return data[a - b:a + n - b]
    for b, size in bss_ranges():
        if b <= a and a + n <= b + size:
            return bytes(n)
    return None


def img_cstr(a):
    out = b""
    while True:
        c = img_read(a, 1)
        if c is None:
            raise GlueError("string at %08X is outside the image" % a)
        if c == b"\0":
            return out.decode("latin1")
        out += c
        a += 1


def c_str_bytes(body):
    simple = {"n": 10, "t": 9, "r": 13, "a": 7, "b": 8, "f": 12, "v": 11,
              "\\": 92, "'": 39, '"': 34, "?": 63}
    out, i = bytearray(), 0
    while i < len(body):
        c = body[i]
        i += 1
        if c != "\\":
            out += c.encode("utf-8")
            continue
        if i >= len(body):
            raise GlueError("string %r: ends in a backslash" % body)
        e = body[i]
        i += 1
        if e in simple:
            out.append(simple[e])
        elif e == "x":
            j = i
            while j < len(body) and body[j] in "0123456789abcdefABCDEF":
                j += 1
            if j == i or int(body[i:j], 16) > 0xFF:
                raise GlueError("string %r: bad \\x escape" % body)
            out.append(int(body[i:j], 16))
            i = j
        elif e in "01234567":
            j = i
            while j < len(body) and j < i + 2 and body[j] in "01234567":
                j += 1
            v = int(body[i - 1:j], 8)
            if v > 0xFF:
                raise GlueError("string %r: bad octal escape" % body)
            out.append(v)
            i = j
        else:
            raise GlueError("string %r: unknown escape \\%s" % (body, e))
    return out.decode("latin1")


def same_text(host, content):
    if host == content:
        return True
    try:
        text = host.encode("latin1").decode("utf-8")
    except UnicodeDecodeError:
        return False
    if text == content:
        return True
    try:
        return text == content.encode("latin1").decode("cp932")
    except UnicodeDecodeError:
        return False


def cstr_lit(s):
    return '"' + "".join("\\x%02X" % ord(c) if ord(c) < 32 or ord(c) > 126 or c in '\\"'
                         else c for c in s) + '"'


# ------------------------------------------------------------------ lexing
def mask(text):
    out = list(text)
    i, n = 0, len(text)
    while i < n:
        if text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            for k in range(i, j):
                out[k] = " "
            i = j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            for k in range(i, j):
                if out[k] != "\n":
                    out[k] = " "
            i = j
        elif text[i] in "\"'":
            c = text[i]
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == "\\" else 1
            for k in range(i + 1, min(j, n)):
                out[k] = "x"
            i = j + 1
        else:
            i += 1
    return "".join(out)


def match_close(code, i, open_ch, close_ch):
    depth = 0
    for j in range(i, len(code)):
        if code[j] == open_ch:
            depth += 1
        elif code[j] == close_ch:
            depth -= 1
            if depth == 0:
                return j
    raise GlueError("unbalanced %s at offset %d" % (open_ch, i))


def line_of(text, pos):
    return text.count("\n", 0, pos) + 1


def split_top(s, sep=","):
    parts, depth, cur = [], 0, ""
    for ch in s:
        if ch in "([{<":
            depth += 1
        elif ch in ")]}>":
            depth -= 1
        if ch == sep and depth == 0:
            parts.append(cur)
            cur = ""
        else:
            cur += ch
    if cur.strip():
        parts.append(cur)
    return parts


# ------------------------------------------------------------------ glue block
def parse_glue(text):
    m = GLUE_HDR.search(text)
    if not m:
        return None
    strs, datas = [], {}
    for raw in m.group(1).split("\n")[1:]:
        ln = raw.strip()
        if not ln or ln.startswith("#"):
            continue
        sm = re.match(
            r'^str\s+([0-9A-Fa-f]{8})(?:\s+("(?:[^"\\]|\\.)*"))?(\s+renamed)?'
            r'(?:\s+in\s+([0-9A-Fa-f]{8}))?\s*(?:#.*)?$',
            ln,
        )
        dm = re.match(
            r"^data\s+(\w+)\s+([0-9A-Fa-f]{8})(?:\s+guard\s+([0-9A-Fa-f]{8}))?"
            r"(\s+nocheck)?\s*(?:#.*)?$",
            ln,
        )
        if sm:
            addr = int(sm.group(1), 16)
            content = img_cstr(addr)
            if sm.group(2):
                host = c_str_bytes(sm.group(2)[1:-1])
                if not sm.group(3) and not same_text(host.replace("NULL", "(0)"), content):
                    raise GlueError(
                        "str %08X: source text %r does not match the image %r "
                        "(intended? add `renamed`)" % (addr, host, content)
                    )
            else:
                host = content
            strs.append((addr, host, int(sm.group(4), 16) if sm.group(4) else 0))
        elif dm:
            datas[dm.group(1)] = (
                int(dm.group(2), 16),
                int(dm.group(3), 16) if dm.group(3) else None,
                bool(dm.group(4)),
            )
        else:
            raise GlueError("glue line not understood: %s" % ln)
    return strs, datas, m.start(), m.end()


def guest_view(elem):
    if elem.endswith("*"):
        return "decomp::BePtr<%s>" % elem[:-1].strip()
    if elem in ("u32", "uint32_t", "s32", "int32_t", "int"):
        return "decomp::Be32"
    if elem in ("u16", "uint16_t", "s16", "int16_t", "short"):
        return "decomp::Be16"
    if elem in ("f32", "float"):
        return "decomp::BeF32"
    return elem


def sub_return_types(text, glue_pos):
    """Map sub_XXXXXXXX -> return type from definitions/declarations before the glue block."""
    code = mask(text[:glue_pos])
    out = {}
    for m in re.finditer(
        r"(?:^|[\s;{}])((?:[\w:]+(?:\s*\*|\s*&)?\s+)+)sub_([0-9A-Fa-f]{8})\s*\(",
        code,
    ):
        ret = " ".join(m.group(1).split())
        ret = re.sub(r"\b(static|inline|constexpr|virtual|explicit)\b", "", ret).strip()
        if ret and ret not in ("", "return"):
            out[m.group(2).upper()] = ret
    return out


def has_glue(text):
    return bool(GLUE_HDR.search(text))


def transform(text, path="<src>"):
    g = parse_glue(text)
    if g is None:
        return text
    strs, datas, glue_pos, glue_end = g
    code = mask(text)
    lines = text.split("\n")
    edits = {}  # line index -> new line
    used_data = set()

    def set_line(idx, new):
        if idx in edits and edits[idx] != new:
            raise GlueError("%s:%d: two rewrites on one line" % (path, idx + 1))
        edits[idx] = new

    # ---- data statics
    pos = 0
    li = 0
    while li < len(lines):
        ln = lines[li]
        mln = code[pos:pos + len(ln)]
        start = pos
        pos += len(ln) + 1
        li += 1
        if start >= glue_pos:
            continue
        sm = re.match(
            r"^(\s*)static\s+(const\s+)?([\w:]+(?:\s*\*)?)\s+(\w+)\s*"
            r"((?:\[[^\]]*\])*)\s*(=|\(|;)",
            mln,
        )
        if not sm or sm.group(4) not in datas:
            continue
        name = sm.group(4)
        addr, guard, _nocheck = datas[name]
        used_data.add(name)
        indent = sm.group(1)
        const = sm.group(2) or ""
        elem = sm.group(3).replace(" ", "")
        dims_s = sm.group(5)
        tok = sm.group(6)
        j = start + sm.end() - 1
        if tok == "=":
            k = j + 1
            while k < len(code) and code[k] in " \t\n":
                k += 1
            if k < len(code) and code[k] == "{":
                k = match_close(code, k, "{", "}") + 1
            else:
                k = code.find(";", j)
            semi = code.find(";", k)
        elif tok == "(":
            k = match_close(code, j, "(", ")")
            semi = code.find(";", k)
        else:
            semi = j
        first = line_of(text, start) - 1
        last = line_of(text, semi) - 1
        gv = guest_view(elem)
        dims = re.findall(r"\[([^\]]*)\]", dims_s)
        if guard is not None:
            if dims:
                raise GlueError("%s:%d: guarded static arrays are not supported" % (path, first + 1))
            new = "%s%s& %s = decomp::local_static<%s>(0x%08Xu, 0x%08Xu);" % (
                indent, gv, name, gv, addr, guard)
        elif dims:
            ext = "".join("[%s]" % (d.strip() or "1") for d in dims)
            new = "%s%s%s (&%s)%s = decomp::object_at<%s%s%s>(0x%08Xu);" % (
                indent, const, gv, name, ext, const, gv, ext, addr)
        else:
            new = "%s%s%s& %s = decomp::object_at<%s%s>(0x%08Xu);" % (
                indent, const, gv, name, const, gv, addr)
        if indent == "":
            new = "static " + new
        set_line(first, new)
        for x in range(first + 1, last + 1):
            set_line(x, "")
        if last + 1 > li:
            pos = sum(len(l) + 1 for l in lines[: last + 1])
            li = last + 1

    unused = set(datas) - used_data
    if unused:
        raise GlueError("%s: glue data not found in source: %s" % (path, ", ".join(sorted(unused))))

    # ---- apply line edits
    out_lines = []
    for i, ln in enumerate(lines):
        out_lines.append(edits[i] if i in edits else ln)
    body = "\n".join(out_lines)

    # Re-mask after data edits for call/string rewrites (glue block still at end).
    g2 = parse_glue(body)
    glue_pos = g2[2] if g2 else len(body)
    code = mask(body)

    # ---- string literals -> guest_cstr
    host_to_addr = {}
    for addr, host, _pin in strs:
        host_to_addr[host] = addr

    def rewrite_strings(segment):
        if not host_to_addr:
            return segment
        pieces = []
        last = 0
        for m in STR_LIT.finditer(segment):
            try:
                host = c_str_bytes(m.group(0)[1:-1])
            except GlueError:
                continue
            addr = host_to_addr.get(host)
            if addr is None:
                continue
            pieces.append(segment[last:m.start()])
            pieces.append("decomp::guest_cstr(0x%08Xu)" % addr)
            last = m.end()
        pieces.append(segment[last:])
        return "".join(pieces)

    # ---- sub_XXXXXXXX(...) -> decomp::call<Ret>(0xXXXXXXXX, ...)
    rets = sub_return_types(body, glue_pos)
    pieces = []
    last = 0
    # Only rewrite in the region before the glue block; skip string/comment via mask scan.
    for m in SUB_CALL.finditer(code):
        if m.start() >= glue_pos:
            break
        # Skip definitions: `bool sub_ADDR(`, `bool Class::sub_ADDR(`, etc.
        pre = code[max(0, m.start() - 80):m.start()]
        if pre.rstrip().endswith("::"):
            continue
        dm = re.search(r"(?:^|[\s;{}])((?:[\w:]+(?:\s*\*|\s*&)?\s+)+)$", pre)
        if dm:
            lead = " ".join(dm.group(1).split())
            if lead and lead.split()[0] not in (
                "return", "else", "sizeof", "alignof", "new", "delete", "case", "co_return",
            ):
                continue
        addr_s = m.group(1).upper()
        ret = rets.get(addr_s)
        if ret is None:
            raise GlueError(
                "%s:%d: call to sub_%s with no return type in this file "
                "(declare it, or keep decomp::call)" % (path, line_of(body, m.start()), addr_s)
            )
        close = match_close(code, m.end() - 1, "(", ")")
        args = body[m.end():close].strip()
        if ret == "void":
            repl = "decomp::call<void>(0x%su%s)" % (addr_s, (", " + args) if args else "")
        else:
            repl = "decomp::call<%s>(0x%su%s)" % (ret, addr_s, (", " + args) if args else "")
        # Copy from last to call start from body, with string rewrite on that slice.
        pieces.append(rewrite_strings(body[last:m.start()]))
        pieces.append(repl)
        last = close + 1
    pieces.append(rewrite_strings(body[last:glue_pos]))
    pieces.append(body[glue_pos:])
    out = "".join(pieces)

    # Keep line count stable enough for compiler diagnostics: prepend #line.
    return '#line 1 "%s"\n%s' % (path, out)


def main():
    if len(sys.argv) < 2:
        print(__doc__.strip())
        return 2
    src = sys.argv[1]
    text = open(src, encoding="utf-8", errors="replace").read()
    try:
        out = transform(text, src)
    except GlueError as e:
        sys.exit("autoglue: %s" % e)
    if len(sys.argv) >= 3:
        os.makedirs(os.path.dirname(os.path.abspath(sys.argv[2])) or ".", exist_ok=True)
        open(sys.argv[2], "w", encoding="utf-8").write(out)
    else:
        sys.stdout.write(out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
