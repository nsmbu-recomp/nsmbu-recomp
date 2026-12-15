# A fuller decomp build

The decomp build can run a C++ body from `vendor/decomp` in place of a recompiled function.
Today that covers a small slice of the tree.
This page is the plan to compile and hook as much of that tree as the host build can take, and to keep growing it until a decomp build of NSMBU is the place we change game code.

The normal build stays the default.
The normal link still omits `vendor/decomp`.
The decomp build stays USA 1.3.0 only, the same rule as `--decomp-hooks` in `recomp/recomp.py`.
Current steps stay in [Decompile one function](../developer/decomp.md) and the `decomp-build` skill.

## What the decomp build links today

`tools/decomp_build/gen.py` walks `vendor/decomp` and keeps a function when the previous line is `// Address: 0xXXXXXXXX`, the function has a body, the address is not in `recomp/hooks.txt` or `recomp/hooks_*.txt`, and the file is not listed in `tools/decomp_build/drop.txt`.
`cmake/Decomp.cmake` compiles one generated wrapper per remaining source.
Each wrapper includes that source.
`recomp.py --decomp-hooks` turns each listed address into `hook_ADDR`, and leaves the recompiled body as `f_ADDR_orig`.

Counts on the tree after `70edeef` (recount with the command at the end of this page):

| Count | Meaning |
| --- | --- |
| 135 | `.cpp` files under `vendor/decomp/src` |
| 102 | of those files named in `drop.txt` |
| 33 | `src` files the decomp build compiles |
| 69 | functions in `decomp_hooks.txt` |
| 0 | translation units from `vendor/decomp/lib` |

`drop.txt` is the list of sources that do not compile as host C++.
Their functions stay recompiled.
`vendor/decomp/include` is an include path.
`vendor/decomp/lib` (sead, FFL, G3d, Lyt, Snd, Sys, Eft) is an include path.
Those libraries are not linked.

A boot with `NSMBU_DECOMP=all` turns on every slot that survived that filter.
`NSMBU_DECOMP_FUNCS` and `NSMBU_DECOMP_EXCLUDE` turn slots on or off without a rebuild.
A declaration with an address and no body is not a slot.

## What "as much as possible" means

Three ratios, in this order:

1. `src` files that compile on the host, out of the 135 `.cpp` files under `vendor/decomp/src`.
2. Functions with an address and a body that are slots, out of every such function that is not a port hook.
3. Library functions in `vendor/decomp/lib` that run as host C++, out of the functions the game actually calls.

A higher ratio is the goal.
A ratio of 1 on game `src` is not "the game is decompiled."
Most of the RPX still has no C++ body.
The recompiled image still supplies every function that has no slot, and every library call we have not taken over.

## The reference is the Wind Waker decompilation

[ZeldaWWHDDecomp/wwhd](https://github.com/ZeldaWWHDDecomp/wwhd) is the shape to copy.
It is a verified decompilation of Wind Waker HD, written next to [ZeldaWWHDRecomp](https://github.com/ZeldaWWHDRecomp/ZeldaWWHDRecomp).
It does not build a game by itself.
A decompiled function calls other functions at their original addresses (`gabi::call`), whether or not those functions are decompiled.
The recompiled game from the player's own disc supplies everything else.
That is the hybrid this port already wants.
NSMBU does not have `gabi::call` yet.
A C++ call in `vendor/decomp` names a C++ function, so the wrapper has to see that function's source or the link fails.

The decomp repo splits the work the same way we should:

| Path in wwhd | Role | NSMBU today |
| --- | --- | --- |
| `wwhd_src/` | Decompiled game code, headers, and the libraries that shipped in the RPX | `vendor/decomp/src`, `vendor/decomp/include`, `vendor/decomp/lib` |
| `tools/verify/` | Differential harness: `verify.py`, `autoglue.py`, unit specs under `units/` | `tools/verify/verify.py`, unit specs, `specfile.py`; 100 generated inputs; autoglue not wired yet |
| `tools/decomp/` | Sync, inventory, assert index, RPX xref | `sync_upstream.py`, `inventory.py`, `decomp_index.py`, `xref.py`, `callgraph.py` (see `tools/decomp/README.md`) |
| `docs/` | Matching notes, not the build | `docs/developer/decomp.md` for the current build, this page for the plan |

`autoglue.py` rewrites a unit into compilable glue in the build directory.
The rewrite adds the function entry, a guest view of static data, and the string literals the body needs.
The readable source stays in the repo.
The Wind Waker port's `vendor/ZeldaWWHDRecomp/tools/decomp_build/gen.py` imports that glue and does not `#include` the raw sources the way `tools/decomp_build/gen.py` does here.
NSMBU glue design and rollout phases are in [Adding verify and decomp glue](decomp-autoglue.md).

A unit spec names which sources compile together.
The harness compiles that unit as its own program, runs the new body and the recompiled body on the same inputs, and compares the return value, the memory writes, and the calls.
The wwhd README states the bar for a function that counts as verified: 10,000 generated inputs on two seeds, coverage of the original basic blocks, mutation tests, and in-game swaps compared step by step with the original.
NSMBU's check is the 100-input `verify.py` line and one scripted boot.
Raise toward the wwhd bar as the glue exists.
Do not treat a 100-input `ok` as the finished bar.

Libraries in that repo (JSystem, sead, agl, NintendoWare, SDK helpers) use the same harness as game code.
They are not a second runtime linked beside the guest copy.
Functions the port replaces (Green Hills runtime, applet wrappers) stay recompiled.
That is the rule for `vendor/decomp/lib` and for any NSMBU function that already has a port hook.

## Why most sources stay out

A file is in `drop.txt` because including it in a wrapper fails the host compile, or because a body in that file is known to fault at runtime.
The frame loop in `src/sead/cafe/seadGameFrameworkCafeFrameLoop.cpp` is the named runtime case.
It calls guest function pointers as host pointers.
That slot stays off until those calls go through a trampoline.

Other failures are compile failures.
The wrappers already force `private` and `protected` to `public`, include `tools/decomp_build/host_prefix.h`, and relax aliasing and fast-math (`cmake/Decomp.cmake`).
What remains is source that the host compiler rejects: Cafe-only types, a `register` variable, a static that is not a host object, or a call the wrapper cannot see.
Each file leaves `drop.txt` only after it compiles and after one body in it matches the recompiled function under `tools/verify/verify.py`.

## The shape to build toward

Copy the wwhd hybrid.
Decompiled code runs on the host stack.
A call whose target is not in the same unit goes out by address, the way `gabi::call` does, so `f_ADDR_orig` or `hook_ADDR` runs.
A call whose target is in the same unit stays a C++ call.
`gen.py` already does the address split at the hooked entry.
It does not rewrite calls inside a body.
That rewrite is the glue.

The Wind Waker port's own `ld -r` pass and its guest stack-frame rebuild stay out until one NSMBU function shows it needs them.
The `decomp-build` skill already says to name that function first.
Unit isolation for verify is the wwhd harness, and we do want that.
It is not the same step as `ld -r` on the final link.

Four layers, each one shippable on its own:

1. **Glue one unit.**
   Add a small glue step, modeled on `tools/verify/autoglue.py` in wwhd, that compiles one `vendor/decomp` source which is on `drop.txt` today.
   Unresolved calls become address calls.
   The readable source stays in `vendor/decomp`.
   The glue output stays in the build directory.
   The file stays on `drop.txt` until one body in it matches under `verify.py`.
2. **Every verified body is a slot.**
   `gen.py` already does this for files that are not dropped.
   The work is replacing raw `#include` of those sources with the glue, then emptying `drop.txt`.
   Port hooks stay on the port.
   A decompiled caller that calls a port-hooked function by C++ name skips the port hook.
   The glue must emit an address call at that site.
3. **Unit specs.**
   A spec names the sources that compile together, as `tools/verify/units/` does in wwhd.
   Verify runs the unit as its own program.
   The decomp build then links the units that passed.
   A body that still calls `sub_XXXXXXXX` with no glue prints `decomp: missing` and returns 0.
   The glue is what retires that path.
4. **Libraries under `lib/`.**
   sead, agl, nw_ptcl, FFL, and the NintendoWare trees are the game's own libraries, already decompiled upstream.
   wwhd verified JSystem, sead, agl, and NintendoWare with the same harness as actors.
   Use that rule here.
   Slot a library function only after the unit that contains it verifies.
   Do not link a second host copy of sead beside the guest copy and call it from some sites only.
   Two copies diverge as soon as one side mutates a guest global the other side does not see.

Layer 4 starts only after layer 1 has a repeatable compile-and-verify loop.
Library units are larger, and a bad sead slot faults earlier than a bad course-select slot.

## What we will not do in the first slices

- Make the decomp build the player default.
- Delete `drop.txt` in one change.
- Turn on every new slot in one boot.
  `NSMBU_DECOMP_FUNCS` stays the way to add one address.
- Copy the Wind Waker port's `ld -r` link or its guest stack-frame rebuild before a function shows it needs them.
  Per-unit verify, as in wwhd `tools/verify/units/`, is in scope.
- Treat `nsmbu/editor-assets` as part of this build.
  It is not game code.

## First slice

1. Read `tools/verify/README.md` and `tools/verify/autoglue.py` in [ZeldaWWHDDecomp/wwhd](https://github.com/ZeldaWWHDDecomp/wwhd) before writing NSMBU glue.
   The port's consumer is `vendor/ZeldaWWHDRecomp/tools/decomp_build/gen.py`.
2. Add a small inventory command under `tools/decomp_build/` that prints the three ratios from `gen.py` output and from `drop.txt`.
   The decomp page in developer docs should quote that command once the command exists.
3. Glue the smallest `.cpp` in `drop.txt` whose failure is a host compile error.
   Leave the readable file in `vendor/decomp`.
   Write the glue under the build directory.
   Take that path off `drop.txt` only when the wrapper compiles.
4. Run `python3 tools/verify/verify.py --src SOURCE -only ADDR -n 100 -seed 1` on one address in that file.
   The line ends in `ok`, or the path goes back on `drop.txt`.
   That 100-input run is the gate for the slice.
   The wwhd bar (two seeds, 10,000 inputs, coverage, mutation) is the bar to grow into, not the gate for this slice.
5. Boot once with `NSMBU_DECOMP_FUNCS` set to that address, on the same `NSMBU_TEST_ORIGIN` input as a normal build, and stop at the first step where the traces differ.
   The `decomp-build` skill already describes that pair of boots.

Repeat the slice.
When `drop.txt` no longer names a file, that file's verified bodies are slots on the next decomp configure.
When a library file in `lib/` is the next unit, it uses the same glue and the same gate.
The inventory numbers are the record of progress.

## Recount

```sh
find vendor/decomp/src -name '*.cpp' | wc -l
grep -c '\.cpp$' tools/decomp_build/drop.txt
python3 tools/decomp_build/gen.py --out /tmp/decomp-inventory --drop tools/decomp_build/drop.txt
```

`gen.py` prints the slot count and the skip count.
`/tmp/decomp-inventory/skipped.txt` names each skipped address and why.
