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
    "u64": ("u64", 64, "u64"),
    "s64": ("s64", 64, "s64"),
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
    if kind == "u64":
        return -4
    return 32 if bits >= 32 else bits


def strip_ctor_initializer(head):
    depth = 0
    i = 0
    while i < len(head):
        ch = head[i]
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
        elif ch == ":" and depth == 0:
            if i + 1 < len(head) and head[i + 1] == ":":
                i += 2
                continue
            return head[:i].strip()
        i += 1
    return head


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
        head = strip_ctor_initializer(text.split("{", 1)[0].strip())
        sig = SIG_RE.match(head)
        if not sig:
            raise SystemExit("mkunit: cannot parse %s at %08X: %s" % (path, addr, head))
        is_static = bool(re.search(r"\bstatic\b", head))
        ret_s = (sig.group(1) or "").strip()
        name, params = sig.group(2).strip(), sig.group(3).strip()
        ret_s = ret_s.replace("static", "").replace("inline", "").replace("virtual", "").strip()
        found.append((addr, ret_s, name, params, path, is_static))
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


def wrapper(ret_s, name, params, is_static=False):
    kind, bits, _ctype = classify(ret_s)
    cls, method = (name.rsplit("::", 1) if "::" in name else (None, name))
    exprs = []
    masks = [0] * 8
    islot = 0 if (cls and is_static) else (1 if cls else 0)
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
    if cls and not is_static:
        lines.append("    auto* self = reinterpret_cast<%s*>((uintptr_t)c->r[3]);" % cls)
        if method == cls.split("::")[-1]:
            call = "new (self) %s(%s)" % (method, call_args)
        else:
            call = "self->%s(%s)" % (method, call_args)
    elif cls:
        call = "%s(%s)" % (name, call_args)
    else:
        call = "%s(%s)" % (method, call_args)
    if kind == "void":
        lines.append("    %s;" % call)
    elif kind in ("f32", "f64"):
        lines.append("    c->f[1].ps0 = c->f[1].ps1 = (double)(%s);" % call)
    elif kind == "bool":
        lines.append("    bool result = (%s);" % call)
        lines.append("    c->r[3] = (uint32_t)result;")
    elif kind == "ptr":
        lines.append(
            "    c->r[3] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(%s));"
            % call
        )
    elif kind == "u64":
        lines.append("    {")
        lines.append("        const u64 result = (%s);" % call)
        lines.append("        c->r[3] = static_cast<uint32_t>(result >> 32);")
        lines.append("        c->r[4] = static_cast<uint32_t>(result);")
        lines.append("    }")
    else:
        lines.append("    c->r[3] = (uint32_t)(%s);" % call)
    return "\n".join(lines), masks, ret_bits(kind, bits)


def bank_of(ptype):
    kind, _bits, _c = classify(ptype)
    return "f" if kind in ("f32", "f64") else "i"


def resolve_include(inc_line):
    m = re.match(r'#include\s*[<"]([^>"]+)[>"]', inc_line.strip())
    if not m:
        return None
    rel = m.group(1)
    for base in (
        os.path.join(ROOT, "vendor", "decomp", "include"),
        os.path.join(ROOT, "runtime", "include"),
    ):
        path = os.path.join(base, rel)
        if os.path.isfile(path):
            return path
    return None


def static_from_headers(includes, addr):
    for inc in includes:
        path = resolve_include(inc)
        if not path:
            continue
        lines = open(path).read().splitlines()
        for i, line in enumerate(lines):
            m = ADDR_RE.match(line.strip())
            if not m or int(m.group(1), 16) != addr:
                continue
            for j in range(i + 1, min(i + 6, len(lines))):
                s = lines[j].strip()
                if not s or s.startswith("//"):
                    continue
                return bool(re.search(r"\bstatic\b", s))
    return False


def parse_addr_list(spec):
    out = []
    for part in spec.split(","):
        part = part.strip()
        if part:
            out.append(int(part, 16))
    return out


def read_unit(path):
    srcs = []
    nest = []
    nest_record = ""
    for line in open(path):
        part = line.split("#", 1)[0].strip()
        if not part:
            continue
        bits = part.split(None, 1)
        key = bits[0]
        if key == "src":
            if len(bits) < 2:
                raise SystemExit("mkunit: bad unit line: %s" % line.rstrip())
            srcs.append(bits[1].strip())
        elif key == "nest":
            if len(bits) < 2:
                raise SystemExit("mkunit: bad unit line: %s" % line.rstrip())
            nest.extend(parse_addr_list(bits[1]))
        elif key == "nest-record":
            if len(bits) < 2:
                raise SystemExit("mkunit: bad unit line: %s" % line.rstrip())
            nest_record = bits[1].strip()
        else:
            raise SystemExit("mkunit: bad unit line: %s" % line.rstrip())
    return srcs, nest, nest_record


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--unit")
    ap.add_argument("--src", action="append")
    ap.add_argument("--gen", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--only", default="")
    ap.add_argument(
        "--nest",
        default="",
        help="comma-separated guest addresses whose recompiled bodies are linked for vm_call_exec",
    )
    ap.add_argument(
        "--nest-record",
        default="",
        help="subset of --nest to log before executing (defaults to all --nest addresses)",
    )
    a = ap.parse_args()
    srcs = list(a.src or [])
    unit_nest = []
    unit_nest_record = ""
    if a.unit:
        unit_srcs, unit_nest, unit_nest_record = read_unit(
            os.path.join(ROOT, "tools", "verify", "units", a.unit + ".txt")
        )
        srcs += unit_srcs
    if not srcs:
        raise SystemExit("mkunit: name a unit or --src")
    only = int(a.only, 16) if a.only else None
    nest = list(unit_nest)
    for part in a.nest.split(","):
        part = part.strip()
        if part:
            addr = int(part, 16)
            if addr not in nest:
                nest.append(addr)
    nest_record_spec = unit_nest_record or a.nest_record
    if nest_record_spec.strip():
        nest_record = set(parse_addr_list(nest_record_spec))
    else:
        nest_record = set(nest)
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
    scored_addrs = {addr for addr, *_ in funcs}
    nest_addrs = [addr for addr in nest if addr not in scored_addrs]
    for addr in nest_addrs:
        if not gen.has(addr):
            raise SystemExit("mkunit: nest %08X is not in %s" % (addr, a.gen))
        body = rewrite(gen.text(addr), addr)
        body = body.replace("f_%08X_orig" % addr, "f_%08X" % addr, 1)
        for site in site_names(body):
            if site not in sites:
                sites.append(site)
        orig.append(body)
        orig.append("")
    for addr, ret_s, name, params, _path, is_static in funcs:
        if not gen.has(addr):
            raise SystemExit("mkunit: %08X is not in %s" % (addr, a.gen))
        body = rewrite(gen.text(addr), addr)
        body = body.replace("f_%08X_orig" % addr, "f_%08X" % addr, 1)
        for site in site_names(body):
            if site not in sites:
                sites.append(site)
        orig.append(body)
        orig.append("")
        if not is_static and "::" in name:
            is_static = static_from_headers(includes, addr)
        body, masks, rbits = wrapper(ret_s, name, params, is_static)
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
    for addr, _r, _n, _p, _path, _static in funcs:
        table.append("extern \"C\" void f_%08X(Cpu*);" % addr)
        table.append("extern \"C\" void cand_%08X(Cpu*);" % addr)
    table.append("VerifyRow g_verify_rows[] = {")
    table.extend(rows)
    table.append("};")
    table.append("int g_verify_row_count = %d;" % len(rows))
    table.append("")
    open(os.path.join(a.out, "orig.c"), "w").write("\n".join(orig) + "\n")
    if nest_addrs:
        dispatch = [
            '#include "ppc.h"',
            '#include "vm_gen.h"',
            "",
            "extern void verify_record_guest_call(Cpu* c, uint32_t target);",
            "",
        ]
        for addr in nest_addrs:
            dispatch.append("extern void f_%08X(Cpu* c);" % addr)
        dispatch.append("")
        dispatch.append("void vm_call_exec(Cpu* c, uint32_t target) {")
        dispatch.append("    switch (target) {")
        for addr in nest_addrs:
            dispatch.append("    case 0x%08Xu:" % addr)
            if addr in nest_record:
                dispatch.append("        verify_record_guest_call(c, target);")
            dispatch.append("        f_%08X(c);" % addr)
            dispatch.append("        return;")
        dispatch.append("    default: break;")
        dispatch.append("    }")
        dispatch.append("    verify_record_guest_call(c, target);")
        dispatch.append("}")
        dispatch.append("")
        open(os.path.join(a.out, "nest_dispatch.c"), "w").write("\n".join(dispatch) + "\n")
    elif os.path.isfile(os.path.join(a.out, "nest_dispatch.c")):
        os.remove(os.path.join(a.out, "nest_dispatch.c"))
    open(os.path.join(a.out, "cand.cpp"), "w").write("\n".join(cand) + "\n")
    open(os.path.join(a.out, "table.cpp"), "w").write("\n".join(table) + "\n")
    open(os.path.join(a.out, "sources.txt"), "w").write("\n".join(srcs) + "\n")
    print("mkunit: %d function(s) -> %s" % (len(funcs), a.out))


if __name__ == "__main__":
    main()
