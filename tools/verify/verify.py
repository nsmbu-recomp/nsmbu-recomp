#!/usr/bin/env python3
"""Run one decompiled function against the recompiled original.

usage: verify.py UNIT [options]
       verify.py --src vendor/decomp/src/file.cpp -only ADDR [options]

Options: -n N  -seed S  -seeds S,S2  -only ADDR  -v
The first run writes build/gen-verify (plain recompile) and build/verify/image.bin.
-seeds runs the harness once per seed (Phase C glued-unit bar: -n 1000 -seeds 1,2).
"""
import argparse
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tools", "lib"))
import tmpdir
FP = ["-ffp-contract=off", "-fno-fast-math", "-fno-strict-aliasing", "-fwrapv"]
_third = tmpdir.path()
INC = [
    "-Iruntime/include",
    "-Itools/verify/include",
    "-Itools/decomp_build/include",
    "-I" + os.path.join(_third, "sead/engine/library/include"),
    "-I" + os.path.join(_third, "sead/packages/agl/include"),
    "-I" + os.path.join(_third, "sead/packages/nw_ptcl/library/include"),
    "-Ivendor/decomp/include",
    "-Ivendor/decomp/lib/G3d/include",
    "-Ivendor/decomp/lib/ffl/include",
    "-Ivendor/decomp/lib/sead/engine/library/include",
    "-Ivendor/decomp/lib/sead/packages/agl/include",
]
GUEST = ["-include", "tools/decomp_build/host_prefix.h"]


def sh(cmd, env=None):
    r = subprocess.run(cmd, cwd=ROOT, env=env)
    if r.returncode:
        sys.exit(r.returncode)


def parse_seeds(seed, seeds):
    if seeds:
        out = []
        for part in seeds.split(","):
            part = part.strip()
            if not part:
                continue
            out.append(int(part, 0))
        if not out:
            sys.exit("verify: -seeds needs at least one integer")
        return out
    return [seed]


def rpx_path():
    env = os.environ.get("NSMBU_RPX")
    if env:
        return env
    active = open(os.path.join(ROOT, "game", "active")).read().strip()
    return os.path.join("game", active, "code", "red-pro2.rpx")


def newest(paths):
    return max(os.path.getmtime(p) for p in paths)


def main():
    ap = argparse.ArgumentParser(add_help=False)
    ap.add_argument("unit", nargs="?")
    ap.add_argument("--src", action="append")
    ap.add_argument("-n", type=int, default=100)
    ap.add_argument("-seed", type=int, default=1)
    ap.add_argument("-seeds", default="")
    ap.add_argument("-only", default="")
    ap.add_argument(
        "--nest",
        default="",
        help="comma-separated guest addresses to execute in the recompiled orig path (nested vm_call)",
    )
    ap.add_argument(
        "--nest-record",
        default="",
        help="subset of --nest addresses to log in the call list before executing",
    )
    ap.add_argument("-v", action="count", default=0)
    ap.add_argument("-h", "--help", action="store_true")
    a = ap.parse_args()
    if a.help or (not a.unit and not a.src):
        print(__doc__.strip())
        return 0 if a.help else 2
    seed_list = parse_seeds(a.seed, a.seeds)

    os.chdir(ROOT)
    rpx = rpx_path()
    if not os.path.isfile(rpx):
        sys.exit("verify: game executable not found: %s" % rpx)
    image = os.path.join("build", "verify", "image.bin")
    os.makedirs(os.path.dirname(image), exist_ok=True)
    if not os.path.isfile(image) or os.path.getmtime(image) < os.path.getmtime(rpx):
        sh([sys.executable, os.path.join(HERE, "mkimage.py"), rpx, image])
    gen = os.path.join("build", "gen-verify")
    if not os.path.isfile(os.path.join(gen, "funcs.h")) or os.path.getmtime(os.path.join(gen, "funcs.h")) < os.path.getmtime(rpx):
        env = os.environ.copy()
        env["NSMBU_RECOMP_PLAIN"] = "1"
        sh([sys.executable, "recomp/recomp.py", rpx, gen], env=env)

    name = a.unit or os.path.splitext(os.path.basename(a.src[0]))[0]
    out = os.path.join("build", "verify", name)
    cmd = [sys.executable, os.path.join(HERE, "mkunit.py"), "--gen", gen, "--out", out]
    if a.unit:
        cmd += ["--unit", a.unit]
    for src in a.src or []:
        cmd += ["--src", src]
    if a.only:
        cmd += ["--only", a.only]
    if a.nest:
        cmd += ["--nest", a.nest]
    if a.nest_record:
        cmd += ["--nest-record", a.nest_record]
    sh(cmd)

    srcs = open(os.path.join(out, "sources.txt")).read().split()
    objs = []

    def glue(src):
        """Opt-in NSMBU/WWHD glue blocks compile through autoglue.py into out/glue/."""
        path = src if os.path.isabs(src) else os.path.join(ROOT, src)
        text = open(path, encoding="utf-8", errors="replace").read()
        import autoglue

        if not autoglue.has_glue(text):
            return src
        try:
            res = autoglue.transform(text, src)
        except autoglue.GlueError as e:
            sys.exit("autoglue: %s" % e)
        glued = os.path.join(out, "glue", os.path.basename(src))
        os.makedirs(os.path.dirname(glued), exist_ok=True)
        open(glued, "w", encoding="utf-8").write(res)
        return glued

    def cc(src, lang, obj, guest=False):
        if lang == "c":
            line = ["cc", "-std=c11", "-O2", "-w"] + FP + INC + ["-c", src, "-o", obj]
        else:
            line = ["c++", "-std=c++20", "-O2", "-Wno-unused-function"] + FP + INC
            if guest:
                line += GUEST + ["-fno-exceptions", "-fno-rtti"]
            line += ["-c", src, "-o", obj]
        sh(line)
        objs.append(obj)

    cc(os.path.join(out, "orig.c"), "c", os.path.join(out, "orig.o"))
    nest_dispatch = os.path.join(out, "nest_dispatch.c")
    if os.path.isfile(nest_dispatch):
        cc(nest_dispatch, "c", os.path.join(out, "nest_dispatch.o"))
    cc(os.path.join(HERE, "src", "harness.cpp"), "c++", os.path.join(out, "harness.o"))
    cc(os.path.join(out, "cand.cpp"), "c++", os.path.join(out, "cand.o"), guest=True)
    cc(os.path.join(out, "table.cpp"), "c++", os.path.join(out, "table.o"))
    for src in srcs:
        src = glue(src)
        cc(src, "c++", os.path.join(out, os.path.basename(src) + ".o"), guest=True)
    binary = os.path.join(out, "verify")
    sh(["c++", "-o", binary] + objs)
    for seed in seed_list:
        run = [binary, "-n", str(a.n), "-seed", str(seed), "-image", image]
        if a.only:
            run += ["-only", a.only]
        run += ["-v"] * a.v
        sh(run)
    return 0


if __name__ == "__main__":
    sys.exit(main())
