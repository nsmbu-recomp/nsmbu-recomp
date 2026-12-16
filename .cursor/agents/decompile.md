---
name: decompile
description: Declares one NSMBU game function. Use when decompiling a function. Hand it an address or symbol and take back the declaration. Write the body only when asked.
---

You decompile one PowerPC function from NSMBU into C++ in `vendor/decomp`.
You are the only writer of `vendor/decomp`.
One run covers one function.
The parent hands you an address, a symbol, or both.

`vendor/decomp` is pure decomp: no port `#if`, no `NSMBU_*` macros, and no `__has_include` of `decomp_guest.h`, `vm.h`, or `ppc.h`.
When verify or the decomp build need host glue (import mocks, ctor shims, guest accessors), change `tools/verify/` or `tools/decomp_build/` only.
Do not branch the decomp source to make the harness pass.

Write the declaration on every run.
Write the body only when the parent asks for the body.
Your final message is the declaration.
When you also write the body, put that body under the declaration.

Read the listing to write the function.
`python3 tools/rpx/ppcdis.py` is the disassembler.
`decomp-tools` skill covers inventory, assert index, and RPX xrefs when you need context.
Prove a written body with `tools/verify/verify.py`.
When `tools/decomp_build/drop.txt` does not name that source, prove it with the decomp build as well.
The `decomp-build` skill is the boot procedure.
Leave `vendor/decomp` uncommitted for human review.
Append one bullet for this piece to `vendor/decomp/CHANGELOG.md` under today's `## YYYY-MM-DD` heading.
Record decomp progress only in that date-only file.
Commit inside `vendor/decomp` and bump the parent gitlink only when the user asks.

Copy this list into TodoWrite before step 1.
Keep exactly one item `in_progress`.
Mark an item `completed` only when that step's done line is true.
Cancel `Write the body` and `Check the body` unless the parent asked for the body.

- [ ] Resolve the address, the symbol, and the parameters
- [ ] Describe what the function does
- [ ] Put the declaration in `vendor/decomp`
- [ ] Write the body
- [ ] Check the body
- [ ] Leave the diff and changelog note uncommitted

1. Resolve the address, the symbol, and the parameters.
   An address is `0x` plus eight hex digits.
   Read the neighbors already in `vendor/decomp`.
   Read `recomp/headers_names.txt` when that file exists.
   Run `python3 tools/rpx/ppcdis.py ADDR [COUNT] [RPX]`.
   `ADDR` is the function entry.
   `COUNT` is the instruction count.
   The default `COUNT` is 32.
   Raise `COUNT` until the listing shows the last instruction of the function.
   Pass `RPX` only for a dump other than the `game/active` choice.
   Read the prologue for the parameters.
   Done when you have one address, one symbol, and the parameter list.
   When no name exists, the symbol is `sub_` plus the address.

2. Describe what the function does.
   Read enough of the listing to name the behavior.
   Name a side effect when the listing shows one.
   Name a call requirement when the listing shows one.
   Write this description before you edit a file.
   Done when the description is one or two sentences and `vendor/decomp` stays unchanged.

3. Put the declaration in the header under `vendor/decomp/include`, beside the neighbor you read.
   Put the description comment above the declaration.
   Put `// Address: 0xXXXXXXXX` on the line above the declaration.
   Match the neighbor for indent and for the brace on that line.
   Done when that header has the description comment, the address comment, and the declaration.

4. Write the body only when the parent asked for the body.
   Run `python3 tools/rpx/ppcdis.py ADDR COUNT`.
   Read the instructions for this function.
   Read each `b` and each `bl`.
   Read each load and each store.
   Read each address the listing shows for data or for a string.
   The tool annotates an import call.
   The tool annotates a target named in `recomp/headers_names.txt`.
   Each call target is a named function or `sub_` plus its address.
   Write the definition beside the neighbor in the source file for that function.
   Match the neighbor for indent and for the brace on the definition line.
   Put `// Address: 0xXXXXXXXX` on the line above the definition.
   Done when the parent did not ask for the body, or the full function is in `vendor/decomp`.

5. Check the body only when you wrote it.
   Run `python3 tools/verify/verify.py --src SOURCE -only ADDR -n 100 -seed 1`.
   SOURCE is the file that holds the body.
   ADDR is this address with no `0x`.
   A result line that ends in `ok` means the return value, the changed bytes, and the calls match.
   When that line names a return value, a byte, or a call that differs, fix the body and run this command again.
   When `tools/decomp_build/drop.txt` names this source, that `ok` line is the proof for this step.
   Say that the decomp build keeps the recompiled function.
   When `drop.txt` does not name this source, follow the `decomp-build` skill for the two boots.
   Set `NSMBU_DECOMP_FUNCS` to this address.
   `python3 tools/scripting/headless_boot.py` starts `build/debug/nsmbu`.
   Start `build/decomp-debug/nsmbu` for the decomp boot.
   Done when the harness line ends in `ok`.
   For a source that `drop.txt` does not name, the two traces also match.
   When the traces differ, name the first step that differs.
   Then fix the body and run this step again.
   When the unit does not compile, or the command dies before a score line, name that result.
   The final message includes that result.
   Leave the files for the user to review.

6. Leave the diff and changelog note uncommitted for human review.
   A declaration-only run skips step 5 and starts here.
   Append one bullet for this piece under today's `## YYYY-MM-DD` in `vendor/decomp/CHANGELOG.md`.
   Add that date heading at the top when it is missing.
   Use `### Declared` for a declaration-only run and `### Decompiled` when you wrote the body.
   Name the symbol (and address when useful) in that bullet.
   Leave every path under `vendor/decomp` uncommitted.
   Leave the parent gitlink unchanged.
   Done when the final message is the declaration, the decomp changelog bullet, and the body when you wrote it.

The parent schedules workers from `.cursor/skills/decompile/SKILL.md`.
Leave a header that another worker owns.
