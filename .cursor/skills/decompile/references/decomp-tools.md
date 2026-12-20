# Decomp tools

Analysis commands under `tools/decomp/` and `tools/verify/`.
Upstream pulls use `references/decomp-sync.md`.
Build swap uses `references/decomp-build.md`, and bodies come from the `decompile` subagent.

## Inventory

See how much of `decomp` the decomp build would link today.

```bash
python3 tools/decomp/inventory.py
```

Read `hook slots`, `drop.txt entries`, and `would compile`.
`would compile` is the src count minus every `.cpp` line in `drop.txt`.
Count `wrap_*.cpp` after `gen.py` for the files the decomp build wraps.
Current counts are in `docs/developer/decomp.md`.
Remaining compile work is in `docs/plans/full-decomp-build.md`.

## Assert and string index

Map assert conditions and literals to owning functions in decomp sources.

```bash
python3 tools/decomp/decomp_index.py decomp
```

Use when comparing behavior to disassembly or when naming helpers near asserts.

## RPX cross references

List strings and float constants referenced from each RPX function.

```bash
python3 tools/decomp/xref.py
python3 tools/decomp/xref.py game/usa-1.3.0/code/red-pro2.rpx
```

Requires `game/active` or an explicit RPX path.

## Call-graph name spread

Given existing `// Address` bodies, suggest more addresses that share callee patterns.

```bash
python3 tools/decomp/callgraph.py decomp
```

Output is conservative, confirm each address with `ppcdis` and verify.

## Lift from plain recompile

Sketch decomp-style C from `build/gen-verify`.

```bash
python3 tools/decomp/lift_from_gen.py 024D37A0
```

## Verify harness

Before claiming a body matches the game:

```bash
flock /tmp/nsmbu-verify.lock python3 tools/verify/verify.py \
  --src decomp/src/FILE.cpp -only ADDR -n 100 -seed 1
```

Unit files: `tools/verify/units/*.txt`.
Details: `tools/verify/README.md`.

## Automated checks

```bash
python3 tools/decomp/test_decomp_tools.py
```

## Wind Waker reference

Autoglue is `tools/verify/autoglue.py`.
`verify.py` and `tools/decomp_build/gen.py` run it on opted-in sources.
Self-test: `python3 tools/verify/test_autoglue.py`.
Block format: `tools/verify/README.md`.
Remaining `drop.txt` glue work: `docs/plans/full-decomp-build.md`.
Heavy WWHD pieces (mutate, 10k inputs) stay in `vendor/ZeldaWWHDRecomp/decomp/tools/verify/`.
