# Decompile a call tree

The decompile agent is the only writer of `decomp`.
`decomp` holds only game decomp C++ as it would read on the Wii U side: no port `#if`, no harness includes, and no `NSMBU_*` compile switches.
Verify and the decomp build supply glue from `tools/verify/` and `tools/decomp_build/` (forced `host_prefix.h`, header overrides on the include path, and harness import mocks).
`decomp::be32` / `decomp::call` and the other guest helpers are a last resort when readable C++ cannot pass verify yet; see `decomp/AGENTS.md`.
Pull upstream headers and vendored libraries on a user request with `tools/decomp/sync_upstream.py`.
The sync commands are in [tools/decomp/README.md](../../tools/decomp/README.md).
Inventory, xref, and verify commands are in that same README.
One run writes a call tree from the root the parent names.
Launch one **`decompile`** subagent through Task (`subagent_type` `decompile`).
Pass `model` on that call.
Start on composer.
Swap to grok only after composer fails twice on that tree, or one function in the tree sits 10 minutes without finishing.
Run one subagent at a time.
Modes are **sketch** (pseudocode stub, default while exploring), **declare**, and **decompile** (verified C++).
The disassembler is [`tools/rpx/ppcdis.py`](../../tools/rpx/ppcdis.py).
Run `python3 tools/rpx/ppcdis.py ADDR [COUNT] [RPX]`.

## Loop

The worker steps are in [`.cursor/agents/decompile.md`](../../.cursor/agents/decompile.md).
The parent hands the subagent a root address, a symbol, or both, and the mode.
Pass `this function only` when the run should stop at that root.
Pass a depth when the tree should stop after that many callee levels.
The worker walks `bl` callees, skips imports, and writes each missing function leaf-first so later callers reuse names and types from this run.
A sketch is a declaration plus a `/* Sketch: ... */` C-like pseudocode body with no verify and no assembly (see `decomp/AGENTS.md`).
A decompile replaces that sketch with verified C++.
It leaves `decomp` uncommitted and adds one bullet per written function to [`decomp/CHANGELOG.md`](../../decomp/CHANGELOG.md).
Commit inside `decomp` and bump the parent gitlink only when the user asks.

## Changelog

Track each sketched, declared, or decompiled piece in `decomp/CHANGELOG.md` under today's `## YYYY-MM-DD` heading (newest first, no versions).
Use `### Sketched`, `### Declared`, or `### Decompiled`.
Leave that file and the rest of `decomp` uncommitted for human review.
The top-level [`CHANGELOG.md`](../../CHANGELOG.md) is player-facing only, so decomp symbols, addresses, and header work stay in the decomp changelog.

## Check

Read the listing to write each function in the tree.
Prove each written body with the generated-input harness.
When `tools/decomp_build/drop.txt` does not name that source, prove it with the decomp build as well.
A source named in `drop.txt` is proved by the harness line ending in `ok`.
The decomp build keeps the recompiled function for that source.
When a written source is absent from `drop.txt`, set `NSMBU_DECOMP_FUNCS` to those addresses.
The subagent runs verify for each body, then one decomp build and one compare for the tree.
The port compile omits `decomp`.

## Generated inputs

Run this command for the harness check.

`python3 tools/verify/verify.py --src SOURCE -only ADDR -n 100 -seed 1`

SOURCE is the `decomp` file that holds the body.
ADDR is the address with no `0x`.
The command runs the body and the plain recompile on the same inputs.
The result line ends in `ok` when the return value, the changed bytes, and the calls match.
`verify.py` writes `build/gen-verify` when that directory is missing.
`verify.py` writes `build/verify/image.bin` from the active game executable.
Recorded taps (`mktap`) are not in this repo.

A unit file can name the source:

`python3 tools/verify/verify.py course_select_node -only 024D37A0 -n 100 -seed 1`

## Decomp build

The decomp build swaps a verified C++ body in for the recompiled function.
Configure it with `-DNSMBU_DECOMP=ON` and `-DGEN_DIR` pointed at `build/gen-decomp`.
The normal build stays the default.
The normal link omits `decomp`.
The decomp build stays USA 1.3.0 only, the same rule as `--decomp-hooks` in `recomp/recomp.py`.
Build it with:

```bash
python3 tools/decomp_build/gen.py --out build/gen-decomp --drop tools/decomp_build/drop.txt
python3 recomp/recomp.py game/usa-1.3.0/code/red-pro2.rpx build/gen-decomp --decomp-hooks build/gen-decomp/decomp_hooks.txt
python3 tools/build/build.py --dir build/decomp-debug -- -DNSMBU_DECOMP=ON -DGEN_DIR=$PWD/build/gen-decomp
```

The binary is `build/decomp-debug/nsmbu`.
Compare the two builds with `python3 tools/run/decomp_compare.py --funcs ADDR --exit-frame 600`.
`NSMBU_DECOMP=all` turns on every slot that survived the filter.
`NSMBU_DECOMP=none` runs the recompiled body for every listed function.
`NSMBU_DECOMP_FUNCS` is a comma-separated address list, and only those functions stay on.
`NSMBU_DECOMP_EXCLUDE` is a comma-separated address list, and those functions stay off.

`tools/decomp_build/gen.py` walks `decomp` and keeps a function when the previous line is `// Address: 0xXXXXXXXX` and the function has a body.
It skips a declaration with no body, a header-inline body, a template-class method, a duplicate address, an address in `recomp/hooks/*.ini`, an Address body under `#if 0`, and a file listed in `tools/decomp_build/drop.txt`.
`cmake/Decomp.cmake` compiles one generated wrapper per remaining source.
Each wrapper includes that source.
An opted-in `/* NSMBU glue` source is rewritten into the build directory first.
A source with no glue block is included as written.
The wrappers force `private` and `protected` to `public`, include `tools/decomp_build/host_prefix.h`, and relax aliasing and fast-math.
`recomp.py --decomp-hooks` turns each listed address into `hook_ADDR`, and leaves the recompiled body as `f_ADDR_orig`.

`drop.txt` is the list of sources that stay recompiled.
A file is on that list because the host compile fails, or because a body in that file faults at runtime.
`gen.py` drops a source only when the listed path matches a file it walks.
`decomp/include` is an include path.
`decomp/lib` (sead, FFL, G3d, Lyt, Snd, Sys, Eft) is an include path.
Those libraries are not linked.
`gen.py` collects an Address body under `decomp/lib` when one exists, and wraps only that file.
No `decomp/lib` source has an Address body or a glue block today.

A source opts into glue with a trailing `/* NSMBU glue` block.
`tools/verify/autoglue.py` rewrites that source into the build directory.
The readable file in `decomp` stays the authority.
The glue block format and the check commands are in [tools/verify/README.md](../../tools/verify/README.md).
A glued unit uses `python3 tools/verify/verify.py course_info -only ADDR -n 1000 -seeds 1,2`.
Day-to-day checks stay at `-n 100 -seed 1`.
`CourseInfo.cpp` is the opted-in glue proof.
`src/map/CourseData.cpp` also opts into glue.
No glue `data` or `str` line is in `decomp` today.
Glue rewrites `sub_XXXXXXXX` calls inside an opted-in body.
A named call and a port-hook site stay as written.
`src/system/SaveMgr.cpp` is not on `drop.txt`.
`src/map/CourseData.cpp` is on `drop.txt`.
`drop.txt` still names `src/sead/cafe/seadGameFrameworkCafeFrameLoop.cpp`.
That path is absent from `decomp/src` today.

Recount on 2026-12-20:

| Count | Meaning |
| --- | --- |
| 226 | `.cpp` files under `decomp/src` |
| 147 | `.cpp` lines in `tools/decomp_build/drop.txt` |
| 112 | of those lines that name a file in `decomp/src` |
| 114 | wrappers `gen.py` writes |
| 474 | functions in `decomp_hooks.txt` |
| 96 | Address bodies `gen.py` skipped |
| 0 | linked translation units from `decomp/lib` |

Skip reasons on that recount: 43 dropped Address bodies, 40 header-inline bodies, 9 port hooks, 3 duplicate addresses, and 1 declaration with no body.
`gen.py` labels every dropped Address body `does not compile on the host`.
`inventory.py` prints `would compile` as the src count minus every `.cpp` line in `drop.txt`.
That print is 79 today.
`gen.py` writes one wrapper for each `decomp/src` `.cpp` whose path is not in `drop.txt`.

```sh
python3 tools/decomp/inventory.py
find decomp/src -name '*.cpp' | wc -l
grep -c '\.cpp$' tools/decomp_build/drop.txt
python3 tools/decomp_build/gen.py --out /tmp/decomp-inventory --drop tools/decomp_build/drop.txt
find /tmp/decomp-inventory -name 'wrap_*.cpp' | wc -l
```

`gen.py` prints the slot count and the skip count.
`/tmp/decomp-inventory/skipped.txt` names each skipped address and why.
The plan to compile more of `decomp` than this build does today is [A fuller decomp build](../plans/full-decomp-build.md).
Harness and boot status for written bodies is [Decomp verify progress](../../decomp/docs/verify-progress.md).

## Parallel workers

One worker takes one call tree.
One worker owns the headers that tree writes.
Leave a header that another worker owns.

The Wind Waker recompiler passes this port uses are in the tree.
Randomizer helpers, preserve-registers, and mod-hook flags stay in that tree.
