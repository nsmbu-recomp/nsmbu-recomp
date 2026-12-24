# A fuller decomp build

The decomp build can run a C++ body from `decomp` in place of a recompiled function.
Today that covers a slice of the tree.
This page is the plan to compile and hook as much of that tree as the host build can take, and to keep growing it until a decomp build of NSMBU is the place we change game code.

Current behavior is in [Decompile one function](../developer/decomp.md).
The glue block format is in [tools/verify/README.md](../../tools/verify/README.md).
The build procedure is in [Decompile one function](../developer/decomp.md).

## What "as much as possible" means

Three ratios, in this order:

1. `src` files that compile on the host, out of every `.cpp` file under `decomp/src`.
2. Functions with an address and a body that are slots, out of every such function that is not a port hook.
3. Library functions in `decomp/lib` that run as host C++, out of the functions the game actually calls.

A higher ratio is the goal.
A ratio of 1 on game `src` is not "the game is decompiled."
Most of the RPX still has no C++ body.
The recompiled image still supplies every function that has no slot, and every library call we have not taken over.

## The shape to build toward

Copy the Wind Waker hybrid from [ZeldaWWHDDecomp/wwhd](https://github.com/ZeldaWWHDDecomp/wwhd).
Decompiled code runs on the host stack.
A call whose target is not in the same unit goes out by address, so `f_ADDR_orig` or `hook_ADDR` runs.
A call whose target is in the same unit stays a C++ call.
A named call and a port-hook site still need that rewrite.

Raise the verify bar toward Wind Waker: 10,000 generated inputs on two seeds, coverage of the original basic blocks, mutation tests, and in-game swaps compared step by step with the original.
The current NSMBU bars stay in [Decompile one function](../developer/decomp.md).

Libraries in that repo use the same harness as game code.
They are not a second runtime linked beside the guest copy.
Functions the port replaces stay recompiled.
That is the rule for `decomp/lib` and for any NSMBU function that already has a port hook.

The Wind Waker port's own `ld -r` pass and its guest stack-frame rebuild stay out until one NSMBU function shows it needs them.
Name that function before you add Wind Waker's unit isolation or its guest stack-frame rebuild.
Unit isolation for verify is the Wind Waker harness.
It is not the same step as `ld -r` on the final link.

## Work that is still open

Four layers, each one shippable on its own:

1. **Glue the next dropped unit.**
   Use `tools/verify/autoglue.py` on one `decomp` source that is on `drop.txt` today.
   Pick a dropped source whose host compile fails on a static or a string.
   Add `data` or `str` lines, score one address, then leave `drop.txt` only after a decomp-build boot.
   `CourseData.cpp` opted into glue and is still on `drop.txt`.
2. **Every verified body is a slot.**
   Replace the raw `#include` of sources that have no glue block with the glue.
   Empty `drop.txt` one file at a time.
   A named call and a port-hook site still need an address call.
   A decompiled caller that calls a port-hooked function by C++ name skips the port hook.
   Header-inline Address bodies stay skipped until those Cafe, audio, and effect dependencies compile on the host.
3. **Unit specs that the decomp build links.**
   A spec names the sources that compile together.
   Link the units that passed verify.
   A body that still calls `sub_XXXXXXXX` with no glue prints `decomp: missing` and returns 0.
4. **Libraries under `lib/`.**
   sead, agl, nw_ptcl, FFL, and the NintendoWare trees are the game's own libraries.
   Slot a library function only after the unit that contains it verifies.
   Do not link a second host copy of sead beside the guest copy.

Layer 4 starts only after layer 1 has a repeatable compile-and-verify loop.
Library units are larger, and a bad sead slot faults earlier than a bad course-select slot.

Keep the frame loop off the decomp link until guest function-pointer trampolines exist.
Asset includes stay deferred until a file needs them.

Open checks when a file needs them:

- Constructor and destructor wrappers for a null `this`.
- Shift-JIS `str` compares against the image.
- Lifted bodies from `lift_from_gen.py` as hand-decompiled C++.

## What we will not do yet

- Make the decomp build the player default.
- Delete `drop.txt` in one change.
- Turn on every new slot in one boot.
  `NSMBU_DECOMP_FUNCS` stays the way to add one address.
- Copy the Wind Waker port's `ld -r` link or its guest stack-frame rebuild before a function shows it needs them.
  Per-unit verify is in scope.
- Treat `nsmbu/editor-assets` as part of this build.
  It is not game code.

## Recount

Measure progress with the commands in [Decompile one function](../developer/decomp.md).
When `drop.txt` no longer names a file, that file's verified bodies are slots on the next decomp configure.
A library file with an Address body uses the same glue and the same gate.
