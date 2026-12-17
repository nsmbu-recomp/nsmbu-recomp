---
name: decomp-build
description: "Swap a verified C++ body from vendor/decomp in for its recompiled function. Use when adding the decomp build, when a decompiled body should run in the game, when the user names NSMBU_DECOMP or a decomp function list, or when tools/verify should check a body."
disable-model-invocation: true
---

# Decomp build

The normal build runs the recompiled function.
The decomp build runs the C++ body from `vendor/decomp` in its place.
The normal build stays the default.
The normal link omits `vendor/decomp`.

The build is in the tree.
`tools/decomp_build/gen.py` writes the function list.
Opted-in `/* NSMBU glue` sources are rewritten into `OUT/glue/` before a wrap `#include`s them (same `tools/verify/autoglue.py` as verify).
`tools/decomp_build/drop.txt` names sources that stay recompiled.
`cmake/Decomp.cmake` compiles the wrappers.
`recomp/recomp.py --decomp-hooks` writes `build/gen-decomp`.

Inventory and RPX analysis: `python3 tools/decomp/inventory.py` and the `decomp-tools` skill.
Verify details: [tools/verify/README.md](../../tools/verify/README.md).

## Run

1. Refresh the list.
   `python3 tools/decomp_build/gen.py --out OUT --drop tools/decomp_build/drop.txt`
   Done when `OUT/decomp_hooks.txt` exists.

2. Translate the USA game into `build/gen-decomp`.
   Pass that list to `recomp/recomp.py --decomp-hooks`.
   Leave `build/gen` unchanged.
   Done when `build/gen-decomp/decomp_hooks.txt` matches the list.

3. Build `build/decomp-debug`.
   `python3 tools/build/build.py --dir build/decomp-debug -- -DNSMBU_DECOMP=ON -DGEN_DIR=$PWD/build/gen-decomp`
   The binary is `build/decomp-debug/nsmbu`.
   `just decomp` starts that binary and waits on it.
   Follow Stop in the scripting skill.
   A debug build listens for scripts that import `nsmbu`.
   `nsmbu.scripted_boot` and `headless_boot.py` still pick `build/debug/nsmbu` first.
   Done when that binary exists.

4. Check with two hidden boots from `.cursor/skills/debug/agent-debug.md` loop 3.
   Use the same `NSMBU_TEST_ORIGIN` input on the normal build and the decomp build.
   Ask before you launch the game.
   Done when you can point at the first step where the two runs differ, or at a matching trace.

## Generated inputs

Run this command before the two boots in step 4.

`python3 tools/verify/verify.py --src SOURCE -only ADDR -n 100 -seed 1`

SOURCE is the `vendor/decomp` file that holds the body.
ADDR is the address with no `0x`.
The plain recompile is `build/gen-verify`.
`verify.py` writes that directory when it is missing.
The result line ends in `ok` when the return value, the changed bytes, and the calls match.
When the address is not in `build/gen-verify`, the command stops.
Name that result, then do the boots.
Recorded taps (`mktap`) are not in this repo.
The in-game swap in steps 1 to 4 stays.

## Slots

Default is every listed slot on.
`NSMBU_DECOMP=none` runs `f_ADDR_orig` for every slot.
`NSMBU_DECOMP_FUNCS` is a comma-separated address list, and only those slots stay on.
`NSMBU_DECOMP_EXCLUDE` is a comma-separated address list, and those slots stay off.
A value other than `all` turns every slot off.
`none` wins over `NSMBU_DECOMP_FUNCS`.

A source in `drop.txt` stays recompiled.
A declaration with an address and no body calls the recompiled function at that address.
An Address body under `#if 0` is not a slot (`gen.py` skips those regions).
Keep every unverified sketch in place under `#if 0 // not a decomp slot until verified`; do not delete it.
A guest word load or store in a compiled body is a 4-byte big-endian access.
A call with no address still prints `decomp: missing` and returns 0.
Name that function before you add a different trampoline.

The frame loop (`seadGameFrameworkCafeFrameLoop.cpp`) calls guest function pointers as host pointers.
Those calls fault while that slot is on.
Name that function before you add a trampoline for it.

A decompiled caller that calls a port-hooked function by C++ name skips the port hook.
Guest entry to that address still hits the port hook.

## Limits

The C++ body uses guest addresses.
It does not use Wind Waker's `gabi.h`.
The body runs on the host stack.
Add Wind Waker's unit isolation (`ld -r`) or its guest stack-frame rebuild only when a function needs that behavior.
Say which function needs it before you add it.
Generated glue and the function list stay in the build directory.
Game files stay gitignored.
