#!/usr/bin/env python3
"""Build one verification unit from vendor/decomp address comments and build/gen-verify.

usage: mkunit.py --unit NAME --gen DIR --out DIR [--only HEX] [--src FILE ...]
"""
import argparse
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from funcdb import GenIndex

ADDR_RE = re.compile(r"^// Address: 0x([0-9A-Fa-f]{8})\s*$")
SIG_RE = re.compile(
    r"^(?:(.*)\s+)?([A-Za-z_~][\w:~]*)\s*\((.*)\)\s*(?:const)?\s*$", re.S
)
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))

WIDTH = {
    "bool": ("bool", 1, "bool"),
    "u8": ("int", 8, "u8"),
    "s8": ("int", 8, "s8"),
    "char": ("int", 8, "char"),
    "u16": ("int", 16, "u16"),
    "s16": ("int", 16, "s16"),
    "short": ("int", 16, "short"),
    "u32": ("int", 32, "u32"),
    "s32": ("int", 32, "s32"),
    "int": ("int", 32, "int"),
    "f32": ("f32", 32, "f32"),
    "float": ("f32", 32, "float"),
    "f64": ("f64", 64, "f64"),
    "double": ("f64", 64, "double"),
    "void": ("void", 0, "void"),
}


def classify(type_name):
    if not type_name.strip():
        return "void", 0, "void"
    raw = " ".join(type_name.replace("&", " * ").split())
    if "*" in raw:
        ctype = " ".join(type_name.replace("&", "*").split())
        return "ptr", 32, ctype
    base = raw.replace("const", "").replace("unsigned", "").replace("signed", "").strip()
    if base in WIDTH:
        kind, bits, ctype = WIDTH[base]
        return kind, bits, ctype
    return "int", 32, base


def mask_for(kind, bits):
    if kind == "ptr" or kind in ("f32", "f64", "void"):
        return 0
    if bits >= 32:
        return 0
    if bits <= 0:
        return 0
    return (1 << bits) - 1


def ret_bits(kind, bits):
    if kind == "void":
        return 0
    if kind == "f32":
        return -2
    if kind == "f64":
        return -3
    if kind == "bool":
        return 8
    return 32 if bits >= 32 else bits


def parse_funcs(path):
    lines = open(path).read().splitlines()
    found = []
    i = 0
    while i < len(lines):
        m = ADDR_RE.match(lines[i].strip())
        if not m:
            i += 1
            continue
        addr = int(m.group(1), 16)
        buf = []
        j = i + 1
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
        sig = SIG_RE.match(head)
        if not sig:
            raise SystemExit("mkunit: cannot parse %s at %08X: %s" % (path, addr, head))
        ret_s = (sig.group(1) or "").strip()
        name, params = sig.group(2).strip(), sig.group(3).strip()
        ret_s = ret_s.replace("static", "").replace("inline", "").replace("virtual", "").strip()
        found.append((addr, ret_s, name, params, path))
    return found


def rewrite(body, addr):
    if re.search(r"\bhook_%08X\(c\)" % addr, body):
        raise SystemExit("mkunit: %08X is a port hook in this gen dir" % addr)
    body = re.sub(r"\n\s*MUSTTAIL return f_[0-9A-F]{8}(?:_orig)?\(c\);\s*(?=\n\})", "\n", body)
    body = re.sub(r"MUSTTAIL return f_([0-9A-F]{8})\(c\);", r"vm_call(c, 0x\1u); return;", body)
    body = re.sub(r"MUSTTAIL return ppc_dispatch\(c\);", r"vm_call(c, c->pc); return;", body)
    body = re.sub(r"\bf_([0-9A-F]{8})\(c\)", r"vm_call(c, 0x\1u)", body)
    body = re.sub(r"\b(imp_[A-Za-z0-9_]+)\(c\)", r'vm_import(c, "\1")', body)
    body = re.sub(
        r'MUSTTAIL return vm_import\(c, "([^"]+)"\);',
        r'vm_import(c, "\1"); return;',
        body,
    )
    return body


def site_names(body):
    return re.findall(r"\b(site_[A-Za-z0-9_]+)\s*\(", body)


def split_params(params):
    if not params or params == "void":
        return []
    parts, buf, depth = [], "", 0
    for ch in params:
        if ch == "," and depth == 0:
            parts.append(buf.strip())
            buf = ""
            continue
        if ch in "<(":
            depth += 1
        elif ch in ">)":
            depth -= 1
        buf += ch
    if buf.strip():
        parts.append(buf.strip())
    return parts


def arg_expr(type_name, reg):
    kind, bits, ctype = classify(type_name)
    if kind == "f32":
        return "((f32)c->f[%d].ps0)" % reg, "f"
    if kind == "f64":
        return "((f64)c->f[%d].ps0)" % reg, "f"
    if kind == "ptr":
        return "reinterpret_cast<%s>((uintptr_t)c->r[%d])" % (ctype, reg), "i"
    if kind == "bool":
        return "((bool)(c->r[%d] & 1u))" % reg, "i"
    return "((%s)c->r[%d])" % (ctype, reg), "i"


def drop_default(part):
    buf, depth = "", 0
    for ch in part:
        if ch == "=" and depth == 0:
            break
        if ch in "<(":
            depth += 1
        elif ch in ">)":
            depth -= 1
        buf += ch
    return buf.strip()


def param_type(part):
    part = drop_default(part)
    m = re.match(r"^(.*?)([A-Za-z_][\w]*)\s*$", part)
    if not m or not m.group(1).strip():
        return part
    return m.group(1).strip()


def wrapper(ret_s, name, params):
    kind, bits, _ctype = classify(ret_s)
    cls, method = (name.rsplit("::", 1) if "::" in name else (None, name))
    exprs = []
    masks = [0] * 8
    islot = 1 if cls else 0
    fslot = 1
    for part in split_params(params):
        raw = drop_default(part)
        is_ref = "&" in raw
        ptype = param_type(part).replace("&", "*")
        if not ptype or ptype == "void":
            continue
        if bank_of(ptype) == "f":
            expr, _b = arg_expr(ptype, fslot)
            exprs.append(expr)
            fslot += 1
            continue
        expr, _b = arg_expr(ptype, 3 + islot)
        if is_ref and classify(ptype)[0] == "ptr":
            expr = "(*%s)" % expr
        pk, pb, _c = classify(ptype)
        if islot < 8:
            masks[islot] = mask_for(pk, pb)
        exprs.append(expr)
        islot += 1
    call_args = ", ".join(exprs)
    lines = ["    vm_bind(c);"]
    if cls:
        lines.append("    auto* self = reinterpret_cast<%s*>((uintptr_t)c->r[3]);" % cls)
        if method == cls.split("::")[-1]:
            call = "new (self) %s(%s)" % (method, call_args)
        else:
            call = "self->%s(%s)" % (method, call_args)
    else:
        call = "%s(%s)" % (method, call_args)
    if kind == "void":
        lines.append("    %s;" % call)
    elif kind in ("f32", "f64"):
        lines.append("    c->f[1].ps0 = c->f[1].ps1 = (double)(%s);" % call)
    elif kind == "bool":
        # A tail call leaves the callee's r3 in place. A predicate that makes no
        # guest call leaves r3 alone, and the bool result is the return value.
        lines.append("    uint32_t r3_in = c->r[3];")
        lines.append("    bool result = (%s);" % call)
        lines.append("    if (c->r[3] == r3_in)")
        lines.append("        c->r[3] = (uint32_t)result;")
    else:
        lines.append("    c->r[3] = (uint32_t)(%s);" % call)
    return "\n".join(lines), masks, ret_bits(kind, bits)


def bank_of(ptype):
    kind, _bits, _c = classify(ptype)
    return "f" if kind in ("f32", "f64") else "i"


def read_unit(path):
    srcs = []
    for line in open(path):
        part = line.split("#", 1)[0].strip()
        if not part:
            continue
        bits = part.split()
        if bits[0] != "src" or len(bits) < 2:
            raise SystemExit("mkunit: bad unit line: %s" % line.rstrip())
        srcs.append(bits[1])
    return srcs


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--unit")
    ap.add_argument("--src", action="append")
    ap.add_argument("--gen", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--only", default="")
    a = ap.parse_args()
    srcs = list(a.src or [])
    if a.unit:
        srcs += read_unit(os.path.join(ROOT, "tools", "verify", "units", a.unit + ".txt"))
    if not srcs:
        raise SystemExit("mkunit: name a unit or --src")
    only = int(a.only, 16) if a.only else None
    funcs = []
    includes = []
    preamble = []
    for src in srcs:
        for line in open(os.path.join(ROOT, src)):
            s = line.strip()
            if s.startswith("#define NSMBU_"):
                preamble.append(s)
            if s.startswith("#include"):
                includes.append(s)
        for item in parse_funcs(os.path.join(ROOT, src)):
            if only is None or item[0] == only:
                funcs.append(item)
    if not funcs:
        raise SystemExit("mkunit: no function body matched")
    os.makedirs(a.out, exist_ok=True)
    gen = GenIndex(a.gen)
    orig = ['#include "ppc.h"', '#include "vm_gen.h"', ""]
    cand = (
        ['#include "harness_api.h"', "#include <new>", '#include "decomp_guest.h"', ""]
        + preamble
        + includes
        + [""]
    )
    rows = []
    sites = []
    for addr, ret_s, name, params, _path in funcs:
        if addr not in gen.loc:
            raise SystemExit("mkunit: %08X is not in %s" % (addr, a.gen))
        body = rewrite(gen.text(addr), addr)
        body = body.replace("f_%08X_orig" % addr, "f_%08X" % addr, 1)
        for site in site_names(body):
            if site not in sites:
                sites.append(site)
        orig.append(body)
        orig.append("")
        body, masks, rbits = wrapper(ret_s, name, params)
        cand.append("extern \"C\" void cand_%08X(Cpu* c) {" % addr)
        cand.append(body)
        cand.append("}")
        cand.append("")
        mask_s = ", ".join("0x%Xu" % m for m in masks)
        rows.append(
            "    { 0x%08Xu, \"%s\", f_%08X, cand_%08X, %d, { %s } },"
            % (addr, name.replace("\\", "\\\\").replace('"', '\\"'), addr, addr, rbits, mask_s)
        )
        cand.append("extern \"C\" void f_%08X(Cpu*);" % addr)
    for site in sites:
        orig.insert(3, "static void %s(Cpu* c) { (void)c; }" % site)
    # f_ declarations belong with the table, which is C++ and calls the C originals.
    table = ['#include "harness_api.h"', ""]
    for addr, _r, _n, _p, _path in funcs:
        table.append("extern \"C\" void f_%08X(Cpu*);" % addr)
        table.append("extern \"C\" void cand_%08X(Cpu*);" % addr)
    table.append("VerifyRow g_verify_rows[] = {")
    table.extend(rows)
    table.append("};")
    table.append("int g_verify_row_count = %d;" % len(rows))
    table.append("")
    open(os.path.join(a.out, "orig.c"), "w").write("\n".join(orig) + "\n")
    open(os.path.join(a.out, "cand.cpp"), "w").write("\n".join(cand) + "\n")
    open(os.path.join(a.out, "table.cpp"), "w").write("\n".join(table) + "\n")
    open(os.path.join(a.out, "sources.txt"), "w").write("\n".join(srcs) + "\n")
    print("mkunit: %d function(s) -> %s" % (len(funcs), a.out))


if __name__ == "__main__":
    main()
