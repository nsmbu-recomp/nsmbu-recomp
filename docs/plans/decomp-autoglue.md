# Adding verify and decomp glue

This page is the plan to port Wind Waker–style **autoglue** so more of `decomp` can compile in the verify harness and, later, in the decomp build.
Phases A, B, and C are landed (`tools/verify/autoglue.py`, `tools/decomp_build/gen.py` glue path, glued-unit `-n`/`-seeds`, multi-file units, lib collect).
Current behavior is in [Decompile one function](../developer/decomp.md), [tools/verify/README.md](../../tools/verify/README.md), and the broader roadmap in [A fuller decomp build](full-decomp-build.md).

## What glue is

Decompiled game C++ is written for readability: methods, file-scope `static` tables, string literals, class-typed locals, and calls to helpers in other translation units.
The host build is not the original Green Hills link.
It is a **hybrid**: some bodies run as C++ on the host stack; everything else stays in the recompiled RPX and is reached **by address**.

**Glue** is a source-to-source step that rewrites one opt-in file into something the host compiler can link for a **single verification unit**, without changing the readable text in git.
The rewrite output lives under `build/` (verify tree or `gen-decomp` filt dir).
The repo copy stays the authority for humans and diffs.

Wind Waker HD implements this as `autoglue.py` in [ZeldaWWHDDecomp/wwhd](https://github.com/ZeldaWWHDDecomp/wwhd) and in this tree’s vendor copy at `vendor/ZeldaWWHDRecomp/decomp/tools/verify/autoglue.py`.
NSMBU runs that step from `tools/verify/autoglue.py` for opted-in sources.

## What glue changes in a file

The WWHD tool documents the contract.
A file opts in with a trailing comment block (`/* WWHD glue` … `*/`) and function markers (`/* 022A400C */` before each glued function).
Before compile, autoglue:

| Transform | Why |
| --- | --- |
| Insert harness entry after `{` | Registers the function under test and sets up nested-call recording (`WWHD_GLUE_FUNC`, `VERIFY`) |
| Map `static` data via glue `data` lines | Guest objects live at RPX addresses; initialisers are checked against `image.bin` |
| Map string literals via glue `str` lines | Host spelling can differ; runtime uses guest bytes at the address |
| Turn some class-typed locals into guest stack slots | Host objects would not match guest layout |
| Resolve includes of generated asset headers | Model data tables become guest views |

Calls **inside** the unit stay C++ names.
Calls **outside** the unit go through the guest ABI (`gabi::call` in WWHD).
That inside/outside split is what lets a `.cpp` on `drop.txt` compile without linking the whole game.

NSMBU’s `tools/decomp_build/gen.py` already rewrites at the **wrapper** layer: trampolines for declaration-only addresses, guest endian loads, and fn-pointer helpers.
It does **not** rewrite bodies for statics, strings, or unresolved callees inside a function.
That gap is why 102 of 135 `src` files remain on `tools/decomp_build/drop.txt` after the inventory in [full-decomp-build.md](full-decomp-build.md).

## NSMBU today vs the target

| Piece | Without glue | With glue (landed) |
| --- | --- | --- |
| Verify candidate | `mkunit.py` wraps signatures; compiles listed `src` files raw | Glued copy under `build/verify/...` is compiled instead |
| Callees in body | C++ name must resolve or link fails | Address call via `decomp::call` / harness `vm_call` |
| File-scope statics | Host `static` (often wrong or non-compiling) | Guest view at address from glue block |
| Decomp build | `#include` raw `decomp` in `wrap_*.cpp` | Opted-in files include glued output from build dir |
| Plain recompile | `build/gen-verify` | Unchanged; still the oracle for verify |

The verify harness already mocks callees (`vm_call`, `decomp::call` in `tools/verify/include/decomp_guest.h`).
Glue’s job is to **emit** those address calls and guest data views from decomp-style source, the way WWHD emits `gabi::call`.

## Design choices for NSMBU

### 1. Marker name and glue block

Use `/* NSMBU glue` as the primary marker so NSMBU-owned sources are obvious.
The parser can also accept `/* WWHD glue` when reading ported snippets from the vendor tree.
Function markers should stay `// Address: 0xXXXXXXXX` lines we already use for slots and verify; autoglue can treat the next function body as glued when the file opts in, without a second address comment style.

### 2. Harness macros instead of `gabi.h`

WWHD inserts `WWHD_GLUE_FUNC` and `VERIFY(addr, fn)`.
NSMBU should add thin macros in `tools/verify/include/` (or generated per unit) that:

- Bind `Cpu*` the way `cand_*` entry points already do in `mkunit.py`.
- Record nested calls through `vm_note_call` / `decomp::call` with the correct guest address.
- Register the function in the verify table without duplicating `mkunit`’s signature parsing.

A first slice can keep **mkunit-generated wrappers** for the function under test and limit autoglue to **statics, strings, and unresolved calls inside the body**.

### 3. Image and BSS

WWHD `autoglue.py` reads `build/verify/image.bin` and BSS ranges from the RPX.
NSMBU already builds `image.bin` in `verify.py` via `mkimage.py`.
Reuse that format; wire `bss_ranges()` to `tools/rpx/rpx.py` and `game/active` the way `xref.py` does.

### 4. Unit specs

`tools/verify/units/*.txt` already list `src` paths.
`specfile.py` expands `include` lines.
After glue exists, `verify.py` should:

1. Expand the unit spec.
2. For each opted-in source, run `autoglue.py` → `build/verify/<unit>/glue/<basename>.cpp`.
3. Compile glued files instead of raw `decomp` paths.

`drop.txt` files are verified **before** they leave the list; decomp `gen.py` should consume the same glued artifacts only after verify passes.

### 5. Port hooks

Addresses in `recomp/hooks.txt` must not become C++ calls that bypass the port hook.
`mkunit.py` already errors on `hook_ADDR` in plain gen.
Glue must emit an **address call** at those sites, same rule as WWHD.

### 6. What we will not copy first

- Wind Waker `ld -r` partial linking and guest stack-frame rebuild ([full-decomp-build.md](full-decomp-build.md) defers until one function needs them).
- Thousands of WWHD unit files and mutation/cascade tooling; port glue first, raise input count later.
- Linking a second host copy of `decomp/lib` beside the guest image (library glue follows the same unit rule, not a parallel runtime).

## Implementation phases

### Phase A — Minimal autoglue (verify only) — done

**Goal:** Opted-in sources glue under `build/verify/.../glue/` and score `ok` on at least one address.

1. [x] Rewrite a **subset** of WWHD `autoglue.py` into `tools/verify/autoglue.py` (paths, `NSMBU glue`, RPX from `game/active`).
2. [x] Support glue lines: `str`, `data`, and `data … guard`; defer assets includes until a file needs them.
3. [x] Rewrite `sub_XXXXXXXX(...)` call sites to `decomp::call` inside glued bodies only (definitions stay).
4. [x] `verify.py` runs autoglue on opted-in sources before `cc`/`c++`.
5. [x] Document the glue block format in [tools/verify/README.md](../../tools/verify/README.md).

**First proof:** `decomp/src/game_info/CourseInfo.cpp` opts in with an empty glue block.
Readable `sub_024D3918` / `sub_024D3930` (and related) call sites become `decomp::call`.
`verify.py` scores `024D3928` / `024D3940` / `024D3888` `100/100 ok` (seed 1).
Self-test: `python3 tools/verify/test_autoglue.py`.

**Next Phase A follow-up:** pick the smallest `drop.txt` file whose failure is a host static (not the frame loop), add `data`/`str` lines, score one address, then leave `drop.txt` only after a decomp-build boot.
`seadGameFrameworkCafeFrameLoop.cpp` stays out until guest fn-pointer trampolines are designed.

### Phase B — Decomp build consumer — done (gen path)

**Goal:** The same glued translation unit can feed `tools/decomp_build/gen.py` instead of raw `#include`.

1. [x] `gen.py` `_include_path` runs `tools/verify/autoglue.py` and writes `OUT/glue/<basename>.cpp` (cmake `nsmbu_decomp_prepare` already calls `gen.py`).
2. [x] Remove a source from `drop.txt` only after Phase A `ok` and a decomp-build boot for that address (`decompile` skill, decomp build reference).
   First graduate: `src/system/SaveMgr.cpp`.
   Harness `ok` on `029D727C` / `029D7200`.
   Paired boot with `NSMBU_DECOMP_FUNCS=029D727C`.
3. [x] `decomp::object_at` / `local_static` / `guest_cstr` live in both `tools/verify/include/decomp_guest.h` and `tools/decomp_build/include/decomp_guest.h`.

**Proof:** `CourseInfo.cpp` wrap includes `build/.../decomp/glue/CourseInfo.cpp` with `decomp::call` rewrites.
`python3 tools/decomp_build/test_gen.py` covers the glue path.
The glued TU compiles with decomp host flags.
Host link hardening for sketch wraps (newline/`//` scope, skip header-inline Address slots, Cafe `(u32)ptr` shims, `GX2FetchShader` stub fields, drop non-host `src` files) lives in `tools/decomp_build/` and is separate from glue.

### Phase C — Parity with WWHD bar — done

**Goal:** Confidence comparable to WWHD for shipped slots.

1. [x] Raise `-n` and a second seed for glued units (`verify.py -n 1000 -seeds 1,2`).
   Day-to-day decompile checks stay at `-n 100 -seed 1`.
   Coverage and mutation stay deferred until a unit needs them.
2. [x] Expand unit specs under `tools/verify/units/` for multi-file glue (`course_info.txt`: `CourseInfo.cpp` + `CourseInfo_guest_mem.cpp`).
   Helpers in the same unit stay C++ calls; opted-in `sub_*` sites still become `decomp::call`.
3. [x] Library units under `decomp/lib` use the same glue path after game `src` slices are stable.
   `gen.py` `collect()` walks `lib/` (wraps only for Address bodies via `by_path`).
   `test_gen.py` covers lib collect and lib glue `data` rewrite.

**Phase C proof:** `python3 tools/verify/verify.py course_info -only 024D3928 -n 1000 -seeds 1,2` (and `024D3940` / `024D3888`) ends in `ok` on both seeds.

## Success criteria

| Gate | Command or check |
| --- | --- |
| Glue compiles | Verify unit link succeeds with glued sources |
| Behavioral match (daily) | `python3 tools/verify/verify.py …` ends with `ok` (100 inputs, seed 1) |
| Behavioral match (glued / Phase C) | Same with `-n 1000 -seeds 1,2` |
| Inventory | `python3 tools/decomp/inventory.py` shows one fewer `drop.txt` entry when a whole file graduates |
| In-game | `NSMBU_DECOMP_FUNCS` boot matches normal trace on shared input (`decompile` skill, decomp build reference) |

## References

| Resource | Location |
| --- | --- |
| WWHD autoglue source | `vendor/ZeldaWWHDRecomp/decomp/tools/verify/autoglue.py` |
| WWHD verify README | Upstream wwhd `tools/verify/README.md` |
| NSMBU verify | `tools/verify/verify.py`, `mkunit.py`, `decomp_guest.h` |
| NSMBU decomp gen | `tools/decomp_build/gen.py`, `cmake/Decomp.cmake` |
| Broader layers | [full-decomp-build.md](full-decomp-build.md) |
| Analysis helpers | `tools/decomp/decomp_index.py`, `xref.py`, `decompile` skill tools reference |

## Open questions

1. **Constructor / destructor wrappers:** WWHD emits `Class__ct` for GHS `new` when `self` is null.
   NSMBU decomp already uses `new (heap)` patterns; glue rules must match what `mkunit` and `gen.py` expect.
2. **Shift-JIS assert strings:** WWHD `same_text` compares UTF-8 host literals to image bytes.
   NSMBU Japanese debug strings need the same comparison when glue registers `str` lines.
3. **MUSTTAIL / recomp bodies:** Lifted code from `lift_from_gen.py` is a different shape from hand decomp; glue is for `decomp` style first.
4. **Concurrency:** Verify uses `flock`; glued outputs must be per-unit under `build/verify/` to avoid clashes.

When Phase A lands, update [full-decomp-build.md](full-decomp-build.md) first-slice steps and mark this page’s phase checkboxes in the changelog or developer decomp doc as appropriate.