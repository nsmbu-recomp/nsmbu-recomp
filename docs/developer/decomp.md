# Decompile one function

The decompile agent is the only writer of `vendor/decomp`.
`vendor/decomp` holds only game decomp C++ as it would read on the Wii U side: no port `#if`, no harness includes, and no `NSMBU_*` compile switches.
Verify and the decomp build supply glue from `tools/verify/` and `tools/decomp_build/` (forced `host_prefix.h`, header overrides on the include path, and harness import mocks).
Pull upstream headers and vendored libraries with the user-invoked `decomp-sync` skill (`/decomp-sync`, `tools/decomp/sync_upstream.py`).
Inventory, xref, and verify commands are in the model-invoked `decomp-tools` skill (`.cursor/skills/decomp-tools/SKILL.md`) and [tools/decomp/README.md](../../tools/decomp/README.md).
One run writes one function.
The parent follows [`.cursor/skills/decompile/SKILL.md`](../../.cursor/skills/decompile/SKILL.md) and launches one **`decompile`** subagent through Task (`subagent_type` `decompile`).
Pass `model` on that call.
Prefer a composer model when the function is short and the control flow is straight.
Use a grok model when the function is long or the control flow is hard to follow.
The subagent writes the function.
The disassembler is [`tools/rpx/ppcdis.py`](../../tools/rpx/ppcdis.py).
Run `python3 tools/rpx/ppcdis.py ADDR [COUNT] [RPX]`.

## Loop

The parent hands you an address, a symbol, or both.
Resolve the address, the symbol, and the parameters from the prologue and from neighbors in `vendor/decomp`.
Read `recomp/headers_names.txt` when that file exists.
Write one or two sentences on the behavior before you edit.
Put the declaration in the header beside that neighbor.
The comment record is `// Address: 0xXXXXXXXX` and a description comment, in the neighbor's style.
Write the body only when the parent asks for the body.
Take the body from that listing: the instructions, each call, each load and store, and each data address.
Name each call target.
When no name exists, write `sub_` plus the address.
When you wrote the body, the check is step 5 of the agent file.
Step 6 leaves the diff uncommitted for human review and appends one bullet to [`vendor/decomp/CHANGELOG.md`](../../vendor/decomp/CHANGELOG.md).
Commit inside `vendor/decomp` and bump the parent gitlink only when the user asks.

## Changelog

Track each declared or decompiled piece in `vendor/decomp/CHANGELOG.md` under today's `## YYYY-MM-DD` heading (newest first, no versions).
Use `### Declared` for a declaration-only run and `### Decompiled` when the body landed.
Leave that file and the rest of `vendor/decomp` uncommitted for human review.
The top-level [`CHANGELOG.md`](../../CHANGELOG.md) is player-facing only, so decomp symbols, addresses, and header work stay in the decomp changelog.

## Check

Read the listing to write the function.
Prove a written body with the generated-input harness.
When `tools/decomp_build/drop.txt` does not name that source, prove it with the decomp build as well.
A source named in `drop.txt` is proved by the harness line ending in `ok`.
The decomp build keeps the recompiled function for that source.
When that source is not in `drop.txt`, set `NSMBU_DECOMP_FUNCS` to that address.
The subagent runs verify and decomp-build steps from its agent definition.
The port compile omits `vendor/decomp`.

## Generated inputs

Run this command for the harness check.

`python3 tools/verify/verify.py --src SOURCE -only ADDR -n 100 -seed 1`

SOURCE is the `vendor/decomp` file that holds the body.
ADDR is the address with no `0x`.
The command runs the body and the plain recompile on the same inputs.
The result line ends in `ok` when the return value, the changed bytes, and the calls match.
`verify.py` writes `build/gen-verify` when that directory is missing.
`verify.py` writes `build/verify/image.bin` from the active game executable.
Recorded taps (`mktap`) are not in this repo.

A unit file can name the source:

`python3 tools/verify/verify.py course_select_node -only 024D37A0 -n 100 -seed 1`

## Decomp build

The decomp build swaps a verified C++ body in for the recompiled function.
Configure it with `-DNSMBU_DECOMP=ON` and `-DGEN_DIR` pointed at `build/gen-decomp`.
The normal build stays the default.
The procedure is the `decomp-build` skill (`.cursor/skills/decomp-build/SKILL.md`).
`NSMBU_DECOMP=none` runs the recompiled body for every listed function.
`NSMBU_DECOMP_FUNCS` is a comma-separated address list, and only those functions stay on.
`NSMBU_DECOMP_EXCLUDE` is a comma-separated address list, and those functions stay off.

The plan to compile more of `vendor/decomp` than this build does today is [A fuller decomp build](../plans/full-decomp-build.md).
Autoglue (guest statics, strings, and address calls inside bodies) is described in [Adding verify and decomp glue](../plans/decomp-autoglue.md).
Harness and boot status for written bodies is [Decomp verify progress](../plans/decomp-verify-progress.md).

## Parallel workers

One worker takes one function.
One worker owns a shared header.
Leave a header that another worker owns.

The Wind Waker recompiler passes this port uses are in the tree.
Randomizer helpers, preserve-registers, and mod-hook flags stay in that tree.
