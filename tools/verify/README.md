# Verify harness

Compares one decompiled function against the plain recompile on generated inputs.
Adapted from Wind Waker HD decomp verify, with NSMBU guest layout and `decomp::call` mocks.
`decomp` stays pure: harness-only headers under `tools/verify/include/` (and `host_prefix.h`) override ctor behavior, and `decomp_guest.h` models import side effects such as `OSBlockSet` (`0xF0D46869`).

## Quick check

```bash
flock /tmp/nsmbu-verify.lock python3 tools/verify/verify.py \
  --src decomp/src/course_select/CourseSelectNodeType.cpp \
  -only 024D37A0 -n 100 -seed 1
```

Or use a unit file under `units/`:

```bash
python3 tools/verify/verify.py course_select_node -only 024D37A0 -n 100 -seed 1
```

A glued multi-file unit uses a higher bar and more than one seed:

```bash
flock /tmp/nsmbu-verify.lock python3 tools/verify/verify.py course_info \
  -only 024D3928 -n 1000 -seeds 1,2
```

ADDR has no `0x`.
An `ok` line means return value, guest memory writes, and recorded calls match.
The harness uses `build/gen-verify` (`NSMBU_RECOMP_PLAIN=1`) and `build/verify/image.bin` from the active RPX.

## Unit files

Each `units/NAME.txt` lists sources to compile with the candidate:

```text
src decomp/src/course_select/CourseSelectNodeType.cpp
```

`course_info.txt` lists `CourseInfo.cpp` plus `CourseInfo_guest_mem.cpp` so guest loads link with the glued body.
`include OTHER.txt` is supported via `specfile.py` (Wind Waker-style shared snippets).

```bash
python3 tools/verify/specfile.py course_select_node /tmp/expanded.txt
python3 tools/verify/mkunit.py --unit course_select_node --gen build/gen-verify --out build/verify/course_select_node
```

`verify.py` runs `mkunit.py` internally before linking the harness binary.

## Glue

Sources that end with a `/* NSMBU glue` (or `/* WWHD glue`) block are rewritten by `autoglue.py` into `build/verify/<unit>/glue/` before compile.
The readable file in `decomp` stays the authority.
Function markers stay `// Address: 0xXXXXXXXX`.
`mkunit.py` still wraps the function under test from those comments.
`autoglue.py` reads `build/verify/image.bin` and BSS ranges from the active RPX.

| Glue line | Effect |
| --- | --- |
| `str ADDR ["text"]` | Matching string literals become `decomp::guest_cstr(ADDR)` |
| `data NAME ADDR` | `static` `NAME` becomes `decomp::object_at` at that guest address |
| `data NAME ADDR guard GUARD` | Function-local static via `decomp::local_static` |

Call sites `sub_XXXXXXXX(...)` in an opted-in file become `decomp::call<Ret>(0xXXXXXXXX, ...)`.
Definitions stay as C++.
Same-file C++ calls break the harness call log.
The rewrite keeps the nested guest call.
Helpers compiled in the same unit stay C++ calls.
`decomp::object_at`, `decomp::local_static`, and `decomp::guest_cstr` live in `tools/verify/include/decomp_guest.h` and `tools/decomp_build/include/decomp_guest.h`.

```bash
python3 tools/verify/test_autoglue.py
python3 tools/verify/autoglue.py decomp/src/game_info/CourseInfo.cpp | less
```

`tools/decomp_build/gen.py` runs the same glue step and includes `OUT/glue/` copies in decomp wraps.
`gen.py` also collects Address bodies under `decomp/lib`.
Only those lib files get wraps.
A named call, a port-hook site, and a file with no glue block stay as written.
No glue `data` or `str` line is in `decomp` today.
`CourseInfo.cpp` is the glue proof.
`src/map/CourseData.cpp` also opts into glue and is still on `drop.txt`.
The remaining work to glue more `drop.txt` files is in [A fuller decomp build](../../docs/plans/full-decomp-build.md).
Reference: `vendor/ZeldaWWHDRecomp/decomp/tools/verify/autoglue.py`.

## Scripts

| Script | Role |
| --- | --- |
| `verify.py` | End-to-end check (mkunit, glue, compile, run) |
| `autoglue.py` | Rewrite opted-in sources for the harness |
| `test_autoglue.py` | Self-test for call and data rewrites |
| `mkunit.py` | Build `orig.c`, `cand.cpp`, and `table.cpp` for one unit |
| `mkimage.py` | Guest memory image from the RPX for static data checks |
| `funcdb.py` | Index `build/gen-verify` by address |
| `specfile.py` | Expand `include` lines in unit specs |

## Skills

- [Decompile one function](../../docs/developer/decomp.md) — verify line plus decomp boots
- [tools/decomp/README.md](../decomp/README.md) — inventory and analysis commands
- Agent `decompile` — leave the diff for review after `ok`
