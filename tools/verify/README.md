# Verify harness

Compares one decompiled function against the plain recompile on generated inputs.
Adapted from Wind Waker HD decomp verify, with NSMBU guest layout and `decomp::call` mocks.
`vendor/decomp` stays pure: harness-only headers under `tools/verify/include/` (and `host_prefix.h`) override ctor behavior, and `decomp_guest.h` models import side effects such as `OSBlockSet` (`0xF0D46869`).

## Quick check

```bash
flock /tmp/nsmbu-verify.lock python3 tools/verify/verify.py \
  --src vendor/decomp/src/course_select/CourseSelectNodeType.cpp \
  -only 024D37A0 -n 100 -seed 1
```

Or use a unit file under `units/`:

```bash
python3 tools/verify/verify.py course_select_node -only 024D37A0 -n 100 -seed 1
```

ADDR has no `0x`.
An `ok` line means return value, guest memory writes, and recorded calls match.
The harness uses `build/gen-verify` (`NSMBU_RECOMP_PLAIN=1`) and `build/verify/image.bin` from the active RPX.

## Unit files

Each `units/NAME.txt` lists sources to compile with the candidate:

```
src vendor/decomp/src/course_select/CourseSelectNodeType.cpp
```

`include OTHER.txt` is supported via `specfile.py` (Wind Waker-style shared snippets).

```bash
python3 tools/verify/specfile.py course_select_node /tmp/expanded.txt
python3 tools/verify/mkunit.py --unit course_select_node --gen build/gen-verify --out build/verify/course_select_node
```

`verify.py` runs `mkunit.py` internally before linking the harness binary.

## Scripts

| Script | Role |
| --- | --- |
| `verify.py` | End-to-end check (mkunit, compile, run) |
| `mkunit.py` | Build `orig.c`, `cand.cpp`, and `table.cpp` for one unit |
| `mkimage.py` | Guest memory image from the RPX for static data checks |
| `funcdb.py` | Index `build/gen-verify` by address |
| `specfile.py` | Expand `include` lines in unit specs |

## Glue (planned)

Wind Waker compiles dropped sources through `autoglue.py` (guest statics, strings, nested calls).
NSMBU still `#include`s raw `vendor/decomp` in `tools/decomp_build/gen.py` for sources not on `drop.txt`.
See [decomp-autoglue.md](../../docs/plans/decomp-autoglue.md) and [full-decomp-build.md](../../docs/plans/full-decomp-build.md).
Reference: `vendor/ZeldaWWHDRecomp/decomp/tools/verify/autoglue.py`.

## Skills

- `decomp-build` — verify line plus decomp boots
- `decomp-tools` — inventory and analysis commands
- Agent `decompile` — leave the diff for review after `ok`
