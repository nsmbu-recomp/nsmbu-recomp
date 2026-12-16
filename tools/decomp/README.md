# Decomp tooling

Scripts beside `vendor/decomp` and the decomp build.
Decomp progress notes go in `vendor/decomp/CHANGELOG.md`, not the port `CHANGELOG.md`.
Several are adapted from [ZeldaWWHDRecomp/decomp/tools](https://github.com/ZeldaWWHDRecomp/ZeldaWWHDRecomp/tree/master/decomp/tools).

## Upstream sync

| Script | Role |
| --- | --- |
| `sync_upstream.py` | Pull `include/` and `lib/*` from forks in `sources.toml` |
| `inline_vendor_libs.py` | Replace nested gitlinks under `vendor/decomp/lib` with plain trees |
| `test_sync_upstream.py` | Catalog test for `sources.toml` |

User-invoked workflow: `/decomp-sync` (`.cursor/skills/decomp-sync/SKILL.md`).

```bash
python3 tools/decomp/sync_upstream.py --dry-run --preset port
python3 tools/decomp/sync_upstream.py --preset port
python3 tools/decomp/test_sync_upstream.py
```

## Build inventory

```bash
python3 tools/decomp/inventory.py
```

Prints `src` `.cpp` count, `tools/decomp_build/drop.txt` size, hook slot count, and the line from `gen.py`.
Same counts as [A fuller decomp build](../../docs/plans/full-decomp-build.md).

## Analysis (WWHD-adapted)

| Script | Role |
| --- | --- |
| `decomp_index.py` | Assert sites and function boundaries under `vendor/decomp/src` |
| `xref.py` | Per-function string and float refs in `red-pro2.rpx` |
| `callgraph.py` | Spread names from existing `// Address` bodies via call order |

```bash
python3 tools/decomp/decomp_index.py vendor/decomp
python3 tools/decomp/xref.py    # default: game/active red-pro2.rpx
python3 tools/decomp/callgraph.py vendor/decomp
```

`xref.py` and `callgraph.py` need a USA 1.3.0 RPX (see `game/active`).
They use `recomp/analyze.Program` and `tools/rpx/rpx.py`.

## Lift recomp C to decomp style

```bash
python3 tools/decomp/lift_from_gen.py ADDR
```

Reads `build/gen-verify` and prints a sketch using `decomp::call`.
Use after a plain recompile exists.
The sketch is not a decompiled body.
`CourseTask::prepare` in `vendor/decomp` is handwritten.

## Verify harness

Differential checks live under `tools/verify/`.
See [tools/verify/README.md](../verify/README.md) and the `decomp-build` skill.

Wind Waker `autoglue.py` is not wired here yet.
The plan is in [decomp-autoglue.md](../../docs/plans/decomp-autoglue.md) and [full-decomp-build.md](../../docs/plans/full-decomp-build.md).
Reference implementation: `vendor/ZeldaWWHDRecomp/decomp/tools/verify/autoglue.py`.

## Tests

```bash
python3 tools/decomp/test_sync_upstream.py
python3 tools/decomp/test_decomp_tools.py
```