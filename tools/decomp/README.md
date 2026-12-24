# Decomp tooling

Scripts beside `decomp` and the decomp build.
Decomp progress notes go in `decomp/CHANGELOG.md`, not the port `CHANGELOG.md`.
Several are adapted from [ZeldaWWHDRecomp/decomp/tools](https://github.com/ZeldaWWHDRecomp/ZeldaWWHDRecomp/tree/master/decomp/tools).

## Upstream sync

| Script | Role |
| --- | --- |
| `sync_upstream.py` | Pull `include/` and `lib/*` from forks in `sources.toml` |
| `inline_vendor_libs.py` | Replace nested gitlinks under `decomp/lib` with plain trees |
| `test_sync_upstream.py` | Catalog test for `sources.toml` |

Run a user-requested pull only.
Default is `--preset port`: `include/` and every `lib/*` tree from the nsmbu Clang forks, plus Abood ninTexUtils.
Add `game` only when you want `src/` and `include/` from `nsmbu/decomp` or `aboood40091/red-pro2`.

```bash
git submodule update --init decomp
git -C decomp checkout master
git -C decomp pull --ff-only
python3 tools/decomp/sync_upstream.py --dry-run --preset port
python3 tools/decomp/sync_upstream.py --preset port
python3 tools/decomp/test_sync_upstream.py
```

Leave the diff uncommitted for human review.
When `decomp/lib/*` are gitlinks again, run `python3 tools/decomp/inline_vendor_libs.py`.

## Build inventory

```bash
python3 tools/decomp/inventory.py
```

Prints `src` `.cpp` count, `tools/decomp_build/drop.txt` size, hook slot count, and the line from `gen.py`.
`would compile` subtracts every `.cpp` line in `drop.txt`, including a path that is absent from `decomp/src`.
Current counts and the wrapper count are in [Decompile one function](../../docs/developer/decomp.md).

## Analysis (WWHD-adapted)

| Script | Role |
| --- | --- |
| `decomp_index.py` | Assert sites and function boundaries under `decomp/src` |
| `xref.py` | Per-function string and float refs in `red-pro2.rpx` |
| `callgraph.py` | Spread names from existing `// Address` bodies via call order |

```bash
python3 tools/decomp/decomp_index.py decomp
python3 tools/decomp/xref.py    # default: game/active red-pro2.rpx
python3 tools/decomp/callgraph.py decomp
```

`xref.py` and `callgraph.py` need a USA 1.3.0 RPX (see `game/active`).
They use `recomp/analyze.Program` and `recomp/rpx.py`.

## Lift recomp C to decomp style

```bash
python3 tools/decomp/lift_from_gen.py ADDR
```

Reads `build/gen-verify` and prints a sketch using `decomp::call`.
Use after a plain recompile exists.
The sketch is not a decompiled body.
`CourseTask::prepare` in `decomp` is handwritten.

## Verify harness

Differential checks live under `tools/verify/`.
See [tools/verify/README.md](../verify/README.md) and [Decompile one function](../../docs/developer/decomp.md).

Opted-in sources go through `tools/verify/autoglue.py` before verify and the decomp build compile them.
The glue block format is in [tools/verify/README.md](../verify/README.md).
The remaining work to glue more `drop.txt` files is in [A fuller decomp build](../../docs/plans/full-decomp-build.md).
Reference implementation: `vendor/ZeldaWWHDRecomp/decomp/tools/verify/autoglue.py`.

## Tests

```bash
python3 tools/decomp/test_sync_upstream.py
python3 tools/decomp/test_decomp_tools.py
```
