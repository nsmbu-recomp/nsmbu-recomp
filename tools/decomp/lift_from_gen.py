#!/usr/bin/env python3
"""Lift one f_ADDR from build/gen-verify into CourseTask-style vendor/decomp C++."""
import argparse
import glob
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))


def find_gen_file(addr: int) -> str:
    gen_dir = os.path.join(ROOT, "build", "gen-verify")
    pat = re.compile(rf"void f_{addr:08X}\(Cpu\* __restrict c\) \{{")
    for path in sorted(glob.glob(os.path.join(gen_dir, "code_*.c"))):
        chunk = open(path, encoding="utf-8", errors="replace").read(4096)
        if pat.search(chunk):
            return path
        if f"f_{addr:08X}" in open(path, encoding="utf-8", errors="replace").read():
            return path
    raise SystemExit(f"function {addr:08X} not found under {gen_dir}")


def extract_func(text: str, addr: int) -> str:
    pat = re.compile(rf"void f_{addr:08X}\(Cpu\* __restrict c\) \{{", re.M)
    m = pat.search(text)
    if not m:
        raise SystemExit(f"function {addr:08X} not found")
    start = m.end()
    depth = 1
    i = start
    while i < len(text) and depth:
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
        i += 1
    body = text[start : i - 1]
    body = re.sub(r"\n\s*MUSTTAIL return f_[0-9A-F]{8}\(c\);\s*$", "", body, flags=re.M)
    return body


def transform_body(body: str) -> str:
    body = re.sub(r"PPC_ENTER\([^)]+\);\s*", "", body)
    body = re.sub(r"PPC_LOOP\(\);\s*", "", body)
    body = re.sub(
        r"c->lr\s*=\s*0x[0-9A-F]+u;\s*f_([0-9A-F]{8})\(c\);",
        r"r3 = decomp::call<u32>(0x\1u, r3, r4, r5, r6, r7, r8, r9, r10);",
        body,
    )
    body = re.sub(
        r"\{ uint32_t t = c->ctr; c->lr = 0x[0-9A-F]+u; c->pc = t; ppc_dispatch\(c\); \}",
        "decomp::call<void>(ctr, reinterpret_cast<void*>(static_cast<uintptr_t>(r3))); r3 = decomp::guest_gpr(3);",
        body,
    )
    body = re.sub(
        r"\{ uint32_t t = ctr; /\* lr \*/ \(void\)0; /\* was lr = 0x[0-9A-F]+u; decomp::call<void>\(t, reinterpret_cast<void\*>\(static_cast<uintptr_t>\(r3\)\)\); r3 = decomp::guest_gpr\(3\); \}",
        "decomp::call<void>(ctr, reinterpret_cast<void*>(static_cast<uintptr_t>(r3))); r3 = decomp::guest_gpr(3);",
        body,
    )
    body = re.sub(r"c->r\[1\]", "sp", body)
    body = re.sub(r"c->r\[(\d+)\]", r"r\1", body)
    body = re.sub(r"\bld32\(", "g_ld32(", body)
    body = re.sub(r"\bst32\(", "g_st32(", body)
    body = re.sub(r"\bld8\(", "g_ld8(", body)
    body = re.sub(r"\bst8\(", "g_st8(", body)
    body = re.sub(r"\bldf32\(", "g_ldf32(", body)
    body = re.sub(r"\bstf32\(", "g_stf32(", body)
    body = re.sub(r"c->f\[0\]\.ps0", "f0", body)
    body = re.sub(r"c->f\[13\]\.ps0", "f13", body)
    body = re.sub(r"c->ctr", "ctr", body)
    body = re.sub(r"c->xer_ca", "xer_so", body)
    body = re.sub(r"c->lr\s*=\s*r0;\s*/\* [0-9A-F]+: 7C0803A6 \*/", "/* mtlr */", body)
    body = re.sub(r"cr_set_s\(c,\s*0,\s*\(int32_t\)([^,]+),\s*([^)]+)\)", r"cr_set_s(cr, xer_so, 0, (int32_t)\1, \2)", body)
    body = re.sub(r"cr_set_u\(c,\s*0,\s*([^,]+),\s*([^)]+)\)", r"cr_set_u(cr, xer_so, 0, \1, \2)", body)
    body = re.sub(r"cr_set_u_m\(c,\s*0,\s*([^,]+),\s*([^,]+),\s*4\)", r"cr_set_u(cr, xer_so, 0, \1, \2)", body)
    body = re.sub(r"cr0_rc\(c,\s*([^)]+)\)", r"cr0_rc(cr, xer_so, \1)", body)
    body = re.sub(
        r"cr_set_f\(c,\s*0,\s*([^,]+),\s*([^)]+)\)",
        r"cr_set_f(cr, xer_so, 0, \1, \2)",
        body,
    )
    body = re.sub(r"if \(!c->cr\[(\d+)\]\)", r"if (!cr[\1])", body)
    body = re.sub(r"if \(c->cr\[(\d+)\]\)", r"if (cr[\1])", body)
    body = re.sub(r"goto L_([0-9A-F]+);", r"goto l_\1;", body)
    body = re.sub(r"L_([0-9A-F]+):", r"l_\1:", body)
    body = re.sub(r"ctr--; if \(ctr != 0\) \{ goto", "ctr--; if (ctr != 0) { goto", body)
    body = re.sub(
        r"\{ uint32_t ea = ([^;]+); \{ double v = g_ldf32\(ea\); f13 = v; f13 = v; \} \}",
        r"f13 = g_ldf32(\1);",
        body,
    )
    body = re.sub(
        r"\{ uint32_t ea = ([^;]+); \{ double v = g_ldf32\(ea\); f0 = v; f0 = v; \} \}",
        r"f0 = g_ldf32(\1);",
        body,
    )
    body = re.sub(
        r"\{ uint32_t ea = ([^;]+); \{ double v = g_ldf32\(ea\); f13 = v; f13 = v; \} \}",
        r"f13 = g_ldf32(\1);",
        body,
    )
    return body


HELPERS = '''
namespace {

inline uint32_t g_ld32(uint32_t ea) { return decomp::be32(ea); }
inline void g_st32(uint32_t ea, uint32_t v) { decomp::be32(ea) = v; }

inline uint8_t g_ld8(uint32_t ea)
{
    return *reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(ea));
}

inline void g_st8(uint32_t ea, uint8_t v)
{
    *reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(ea)) = v;
}

inline float g_ldf32(uint32_t ea) { return static_cast<float>(decomp::bef32(ea)); }
inline void g_stf32(uint32_t ea, float v) { decomp::bef32(ea) = v; }

inline uint32_t rotl32(uint32_t v, int n)
{
    n &= 31;
    return (v << n) | (v >> (32 - n));
}

inline void cr_set_s(uint8_t* cr, uint8_t xer_so, int f, int32_t a, int32_t b)
{
    cr[4 * f + 0] = a < b;
    cr[4 * f + 1] = a > b;
    cr[4 * f + 2] = a == b;
    cr[4 * f + 3] = xer_so;
}

inline void cr_set_u(uint8_t* cr, uint8_t xer_so, int f, uint32_t a, uint32_t b)
{
    cr[4 * f + 0] = a < b;
    cr[4 * f + 1] = a > b;
    cr[4 * f + 2] = a == b;
    cr[4 * f + 3] = xer_so;
}

inline void cr_set_f(uint8_t* cr, uint8_t xer_so, int f, double a, double b)
{
    cr[4 * f + 0] = a < b;
    cr[4 * f + 1] = a > b;
    cr[4 * f + 2] = a == b;
    cr[4 * f + 3] = xer_so;
}

inline void cr0_rc(uint8_t* cr, uint8_t xer_so, uint32_t v)
{
    cr_set_s(cr, xer_so, 0, static_cast<int32_t>(v), 0);
}

}  // namespace
'''

GPR_INIT = """
    for (int gpr_idx = 0; gpr_idx < 32; ++gpr_idx)
    {
        uint32_t const v = decomp::guest_gpr(gpr_idx);
        switch (gpr_idx)
        {
        case 0: r0 = v; break;
        case 3: r3 = v; break;
        case 4: r4 = v; break;
        case 5: r5 = v; break;
        case 6: r6 = v; break;
        case 7: r7 = v; break;
        case 8: r8 = v; break;
        case 9: r9 = v; break;
        case 10: r10 = v; break;
        case 11: r11 = v; break;
        case 12: r12 = v; break;
        case 22: r22 = v; break;
        case 23: r23 = v; break;
        case 24: r24 = v; break;
        case 25: r25 = v; break;
        case 26: r26 = v; break;
        case 27: r27 = v; break;
        case 28: r28 = v; break;
        case 29: r29 = v; break;
        case 30: r30 = v; break;
        case 31: r31 = v; break;
        default: break;
        }
    }
    sp = decomp::guest_gpr(1);
"""


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("addr", help="hex address without 0x")
    ap.add_argument("--gen", default=None, help="path to code_*.c in build/gen-verify")
    ap.add_argument("--name", required=True)
    ap.add_argument("--sig", required=True, help="e.g. void foo(Scene* a, void* b)")
    ap.add_argument("--ret", choices=("void", "bool"), default="void")
    args = ap.parse_args()
    addr = int(args.addr, 16)
    gen_path = args.gen
    if gen_path is None:
        gen_path = find_gen_file(addr)
    elif not gen_path.startswith("/"):
        gen_path = os.path.join(ROOT, gen_path)
    text = open(gen_path, encoding="utf-8", errors="replace").read()
    body = transform_body(extract_func(text, addr))
    prologue = f"""#include <scene/Scene.h>

#include <cstdint>

{HELPERS}

// Address: 0x{addr:08X}
{args.sig}
{{
    uint32_t r0 = 0, r3 = 0, r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0, r10 = 0;
    uint32_t r11 = 0, r12 = 0, r22 = 0, r23 = 0, r24 = 0, r25 = 0, r26 = 0, r27 = 0;
    uint32_t r28 = 0, r29 = 0, r30 = 0, r31 = 0;
    uint32_t sp = decomp::guest_gpr(1);
    uint32_t ctr = 0;
    uint8_t cr[32]{{}};
    uint8_t xer_so = 0;
    double f0 = 0.0;
    double f13 = 0.0;
{GPR_INIT}
"""
    if args.ret == "bool":
        body = re.sub(
            r"return;\s*/\* 02995AD0: 4E800020 \*/",
            "decomp::set_guest_gpr(3, 1u); return true;",
            body,
        )
        body = re.sub(
            r"\}\s*$",
            "",
            body.strip(),
        )
        out = prologue + body + "\n    decomp::set_guest_gpr(3, r3);\n    return static_cast<bool>(r3 != 0);\n}\n"
    else:
        out = prologue + body + "\n}\n"
    sys.stdout.write(out)


if __name__ == "__main__":
    main()