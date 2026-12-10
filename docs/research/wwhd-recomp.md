# Recompiler changes worth taking from Wind Waker

Compared `recomp/` here with `vendor/ZeldaWWHDRecomp/tools/recomp` at `0ba6a4bc` (tag v0.6.2).
The parent gitlink is still `19621fe2`.

Most of that tree is already here, or it exists for the Wind Waker randomizer and the decomp build.
Two changes still affect generated code.
One is the default game translation.
The other is a verification switch that stays off for the game.

## Already in this tree

`crlive.py` is the same file in both trees.
Both trees also have leaf and non-leaf register locals, the static GQR pass, decomp-hook lists, and the write-if-unchanged output file.

This tree goes further, so those Wind Waker files are not a source to copy:

- `recomp.py` translates in a process pool (`--jobs`, `NSMBU_RECOMP_JOBS`).
- `ppc2c.py` and `singleflow.py` leave `round25` out when a multiplier operand is already single precision, including across calls.
- `leaflocal.py` tracks register halves and reloads after a call only what a later read needs (`NSMBU_RECOMP_NONLEAF_LIVE`).
- `analyze.py` finds `bctr` branch islands.
- `mkbuildmap.py` pairs functions when a pack inserts code (the longest increasing subsequence). Wind Waker's first map assumed the same function count in the same order. Its later `Layout` class is a separate case, below.
- A function that exists only in a regional or pack build is named with bit 31 set (`Recompiler.sym`). That is the same idea as Wind Waker `BUILD_ONLY`.

## Store the loaded word on an lfs to stfs copy

`runtime/include/ppc.h` turns a single-precision load into a host cast:

```c
static inline double ldf32(uint32_t ea) { return (double)u32_as_f32(ld32(ea)); }
static inline void stf32(uint32_t ea, double d) { st32(ea, f32_as_u32((float)d)); }
```

On the PowerPC, `lfs` and `stfs` move bits.
A host cast is arithmetic.
It quiets a signalling NaN, and `(float)d` rounds where `stfs` truncates.
Clang also folds some load-then-store pairs into a 32-bit copy and leaves others as conversions, so the same word is not stored every time.

Wind Waker `runtime/include/ppc.h` (`ppc_lfs_value`, `ppc_stfs_bits`) implements Book I 4.6.2 and 4.6.3.
A NaN keeps its sign and payload and stays signalling.
A value that is already a single takes the host conversion, which is exact for every non-NaN word.
The slow store path is the truncation and the denormal case.
Their test walks all 2^32 words (`runtime/tools/ppc_f32_exact_test.c`).

That exact path stops the compiler folding a copy.
`tools/recomp/rawstore.py` puts the fold back, inside one basic block:

- An `lfs` keeps the loaded word in a local `fwN` and converts with `ppc_lfs_value`.
- A later `stfs` of that register, with no call, hook, label, or other write of it in between, stores `fwN`.
- An `stfs` of a register whose last write was a single-precision result stores `f32_as_u32((float)fN)`. That result is already a single and is not a signalling NaN.

The pass runs before `leaflocal.py`, while the statements still say `c->f[N]`.
NSMBU already emits that shape (`F0` and `F1` in `recomp/ppc2c.py`).
The pattern in `rawstore.py` matches it.
Paired-single loads and stores stay on the old path.

Bring `rawstore.py` and `test_rawstore.py` into `recomp/`.
Call the pass from `recomp.py` where Wind Waker does, after the condition-register rewrite and before the leaf locals.
`NSMBU_RECOMP_RAWSTORE=0` turns it off.
`NSMBU_RECOMP_PLAIN=1` turns it off with the other passes.
`report.txt` counts the raw copies and the single-result stores.

The load rewrite calls `ppc_lfs_value`.
That function is in Wind Waker `ppc.h`, not in `recomp/`.
Port `ppc_lfs_value` and `ppc_stfs_bits`, and point `ldf32` and `stf32` at them, in the same change.
Without that, a raw store of a signalling NaN writes the original word while the register still holds the quieted value.

The step is done when `test_rawstore.py` passes, the all-words round trip passes, and a `PLAIN=1` translation does not contain `fwN`.
A normal translation of USA 1.3.0 still builds.
`nsmbu test replay-1-1` reports `player state matched`.

## NaN propagation, for a verification translation only

With the flag off, Wind Waker `ppc2c.py` emits the same arithmetic expressions as before.
With `--ppc-nan-propagation` (or `WWHD_RECOMP_PPC_NAN=1`), `fadd`, `fsub`, `fmul`, `fdiv`, the `fmadd` family, the single-precision forms, and the paired-single forms go through `ppc_nan2` or `ppc_nan3` in `tools/recomp/ppc_nan.h`.

The PowerPC rule, which that header states:

- If `frA` is a NaN, the result is `frA`. Otherwise `frB`. Otherwise `frC`. The `fmadd` family uses that order, not the order of the formula.
- A signalling NaN comes back quieted. The sign and the payload stay.
- An invalid operation with no NaN operand returns the default quiet NaN `0x7FF8000000000000`.

The host compiler may swap the operands of `a + b` or `a * b`, and x86 can make the default NaN negative.
The game translation leaves that as it is.
Wind Waker says the flag is for verification builds.

NSMBU `ppc2c.py` already has `round25` and the single-precision dataflow.
Do not replace that file with Wind Waker's.
Wrap the existing expressions with `nan2` and `nan3`, and leave `NAN_PROPAGATION` false unless the flag is set.
Copy `ppc_nan.h` into the output directory only when the flag is on, the way `recomp.py` copies it next to `funcs.h`.

Bring `test_ppc_nan.py`.
The game build stays byte-for-byte the same translation it is today.
Use the flag when a differential check compares guest float results that include NaNs.

## Small fixes in recomp.py

Wind Waker `_Output` reads with `newline=""` and writes with `newline="\n"`.
NSMBU opens those files in text mode.
On Windows that writes CRLF, and the next comparison can disagree with the text the translator built.
Force `\n` the same way.

Wind Waker `Recompiler._check_names` refuses a build where two addresses would share one generated name.
NSMBU `sym` already aims at that (canonical address, or bit 31 for an inserted function).
The check is the assertion. Run it once after the symbol map is built, before emission.

## Leave these

- `--preserve-registers`. Wind Waker turns it on for a randomized RPX whose helpers do not follow the EABI. It disables the condition-register and local-register passes. This port does not translate a patched RPX.
- `randomizer_compat.py`, `randomizer_experiment.py`, and `mk_randomizer_profile.py`.
- `Layout` in `mkbuildmap.py`. It explains a Japanese global whose fields moved, so the same instruction has a different displacement. Bring it when a regional derive fails and the only difference is that kind of displacement. The NSLU maps already use the longest-increasing-subsequence pairing.
- `decomp_only_hooks_*.txt`. Those hooks exist only in the Wind Waker decomp build. This port's `--decomp-hooks` list is the decomp function list.
- `test_rpx_relocations.py`. It covers a randomizer that changes relocation addends and leaves the section bytes alone. This port does not load that kind of RPX.
- Guest mod-hook flags at the start of every function (`--mod-hooks`). NSMBU mods are not that SDK.
