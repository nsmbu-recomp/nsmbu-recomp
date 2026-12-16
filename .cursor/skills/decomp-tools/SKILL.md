---
name: decomp-tools
description: Inventory vendor/decomp, sync upstream libs, or analyze asserts and RPX xrefs. Use when planning drop.txt work, matching symbols, or refreshing vendored trees.
---

# Decomp tools

Commands under `tools/decomp/` and `tools/verify/`.
Upstream sync is user-invoked as `/decomp-sync` (`decomp-sync` skill).
Build and proof are `decomp-build` and the `decompile` agent.

## Inventory

See how much of `vendor/decomp` the decomp build would link today.

```bash
python3 tools/decomp/inventory.py
```

Read `hook slots`, `drop.txt entries`, and `would compile`.
Cross-check `docs/plans/full-decomp-build.md`.

## Upstream sync

```bash
git submodule update --init vendor/decomp
python3 tools/decomp/sync_upstream.py --dry-run --preset port
python3 tools/decomp/sync_upstream.py --preset port
python3 tools/decomp/test_sync_upstream.py
```

Leave the diff uncommitted for human review.
Record sync or tree notes in `vendor/decomp/CHANGELOG.md`.
Refresh `vendor/decomp/docs/progress.md` when the note is a declare or decompile.
Commit inside `vendor/decomp` and bump the parent gitlink only when the user asks.
Full preset table: `decomp-sync` skill.

## Assert and string index

Map assert conditions and literals to owning functions in decomp sources.

```bash
python3 tools/decomp/decomp_index.py vendor/decomp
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
python3 tools/decomp/callgraph.py vendor/decomp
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
  --src vendor/decomp/src/FILE.cpp -only ADDR -n 100 -seed 1
```

Unit files: `tools/verify/units/*.txt`.
Details: `tools/verify/README.md`.

## Automated checks

```bash
python3 tools/decomp/test_sync_upstream.py
python3 tools/decomp/test_decomp_tools.py
```

## Wind Waker reference

Phase A autoglue is `tools/verify/autoglue.py` (wired from `verify.py`).
Self-test: `python3 tools/verify/test_autoglue.py`.
Later phases and design: `docs/plans/decomp-autoglue.md`.
Heavy WWHD pieces (mutate, 10k inputs) stay in `vendor/ZeldaWWHDRecomp/decomp/tools/verify/`.
