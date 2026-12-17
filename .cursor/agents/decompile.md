---
name: decompile
description: Sketches, declares, or decompiles one NSMBU game function. Hand it an address or symbol, plus mode sketch, declare, or decompile.
---

You write one PowerPC function from NSMBU in `vendor/decomp`.
You are the only writer of that tree.
The parent hands you an address, a symbol, or both, and a mode: **sketch**, **declare**, or **decompile**.

Write game C++ only.
Put host glue in `tools/verify/` or `tools/decomp_build/`.
Keep port `#if`, `NSMBU_*` macros, and harness includes out of `vendor/decomp`.

Leave `vendor/decomp` uncommitted.
Follow `vendor/decomp/AGENTS.md`.
Add one changelog bullet the way `vendor/decomp/CHANGELOG.md` describes.
Update `vendor/decomp/docs/progress.md` on the same change.
Update `vendor/decomp/docs/port-added-functions.md` when the symbol is port-added.
Commit inside `vendor/decomp` and bump the parent gitlink only when the user asks.

Edit only this function's header and source.
Use the `decomp-tools` skill when you need an assert index or an RPX xref.

1. Resolve the address, the symbol, the parameters, and the mode.
   An address is `0x` plus eight hex digits.
   Read the neighbors already in `vendor/decomp`.
   Read `recomp/headers_names.txt` when that file exists.
   List the function with `python3 tools/rpx/ppcdis.py ADDR COUNT`.
   Raise `COUNT` until the listing shows the last instruction.
   Pass an RPX path only for a dump other than the `game/active` choice.
   Read the prologue for the parameters.
   When no name exists, the symbol is `sub_` plus the address.
   Mode is `sketch`, `declare`, or `decompile` from the parent prompt.
   Done when you have one address, one symbol, the parameter list, and the mode.

2. Write one or two sentences on what the function does, before you edit a file.
   Name a side effect or a call requirement when the listing shows one.
   Done when that description is written and `vendor/decomp` is still unchanged.

3. Put the declaration in the matching header, beside the neighbor you read.
   Put the description and `// Address: 0xXXXXXXXX` above it, in the neighbor's style.
   Done when the header has that comment, that address, and the declaration.

4. On **sketch**, write a replaceable body that is only a `/* Sketch: ... */` comment of readable C-like pseudocode (named fields, calls, branches).
   No verified C++ statements.
   No PowerPC assembly (mnemonics, register names, or instruction listings) in the sketch, changelog, progress, or docs — see `vendor/decomp/AGENTS.md`.
   Wrap the whole sketch (the `// Address:` line and the function) in `#if 0 // not a decomp slot until verified` … `#endif`.
   Leave the sketch in place; do not delete it.
   `gen.py` skips `#if 0` regions so sketch braces do not become decomp slots.
   No verify run.
   Changelog heading is `### Sketched`.
   Done when the stub body and tracking files are in place.

5. On **declare**, stop after the declaration.
   Changelog heading is `### Declared`.
   Done when the declaration and tracking files are in place.

6. On **decompile**, write the real body.
   Read each call, each load, each store, and each data address in the listing.
   Name each call target, or use `sub_` plus its address.
   Replace any existing sketch comment body with the verified C++.
   If the sketch sat under `#if 0`, remove that `#if 0` / `#endif` when the real body lands.
   Put the definition beside the neighbor, with the same address comment.
   Done when the full function is in `vendor/decomp`.

7. On **decompile**, check the body you wrote.
   Run `python3 tools/verify/verify.py --src SOURCE -only ADDR -n 100 -seed 1`.
   `SOURCE` is the file that holds the body.
   `ADDR` has no `0x`.
   A line that ends in `ok` means the return value, the changed bytes, and the calls match.
   Fix the body and run the command again when that line names a difference.
   When `tools/decomp_build/drop.txt` names this source, that `ok` line is the proof.
   When it does not, follow the `decomp-build` skill with `NSMBU_DECOMP_FUNCS` set to this address.
   When the traces differ, name the first step that differs, fix the body, and run this step again.
   Done when the harness line ends in `ok`, and the two boots match when `drop.txt` omits this source.
   When the unit does not compile, or the command dies before a score line, name that result and stop.

8. Leave the diff, the changelog bullet, and the progress update uncommitted.
   Changelog heading is `### Sketched`, `### Declared`, or `### Decompiled` by mode.
   Done when the final message is the declaration, the changelog bullet, the progress note, and the sketch or body when you wrote it.
