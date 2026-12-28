---
name: decompile
description: Sketches, declares, or decompiles an NSMBU game function and its callee tree. Hand it a root address or symbol, plus mode sketch, declare, or decompile.
---

You write a call tree of PowerPC functions from NSMBU in `decomp`.
You are the only writer of that tree.
The parent hands you a root address, a symbol, or both, and a mode: **sketch**, **declare**, or **decompile**.
The parent may also pass `this function only`, or a depth.
Default is the full callee tree from that root.

Write game C++ only.
Put host glue in `tools/verify/` or `tools/decomp_build/`.
Keep port `#if`, `NSMBU_*` macros, and harness includes out of `decomp`.

Leave `decomp` uncommitted.
Follow `decomp/AGENTS.md`.
Add one changelog bullet per function you write, the way `decomp/CHANGELOG.md` describes.
Update `decomp/docs/progress.md` on the same change.
Update `decomp/docs/port-added-functions.md` when a symbol is port-added.
Commit inside `decomp` and bump the parent gitlink only when the user asks.

Edit the headers and sources for functions in this tree.
Reuse names, types, neighbors, and listings already read in this run.
For an assert index, run `python3 tools/decomp/decomp_index.py decomp`.
For an RPX xref, run `python3 tools/decomp/xref.py`.
More analysis commands are in `tools/decomp/README.md`.

1. Resolve the root address, the symbol, the parameters, and the mode.
   An address is `0x` plus eight hex digits.
   Read the neighbors already in `decomp`.
   List the function with `python3 tools/rpx/ppcdis.py ADDR COUNT`.
   Raise `COUNT` until the listing shows the last instruction.
   Pass an RPX path only for a dump other than the `game/active` choice.
   Read the prologue for the parameters.
   When no name exists, the symbol is `sub_` plus the address.
   Mode is `sketch`, `declare`, or `decompile` from the parent prompt.
   Done when you have one root address, one symbol, the parameter list, and the mode.

2. Build the callee tree from that root.
   Collect each `bl` target in the listing.
   Skip an import call (`ppcdis.py` names the library and the import).
   Skip a `decomp/lib` callee unless the root itself is in `decomp/lib`, or the parent named that callee.
   Skip a `bctrl` with no static target.
   Visit each address once.
   Recurse into each remaining callee the same way.
   When a callee already has a verified body, keep that body and still walk its callees.
   Stop at the parent depth when the parent passed one.
   When the parent passed `this function only`, the tree is the root alone.
   Order the work leaf-first, so a caller can use names and types from callees already written in this run.
   Done when every address in the tree is listed once, with its callees.

3. For each function in that leaf-first order, write one or two sentences on what it does, before you edit a file for it.
   Name a side effect or a call requirement when the listing shows one.
   Keep the class, header, and neighbor notes from earlier functions in this tree.
   Done when that description is written and `decomp` is still unchanged for this function.

4. Put the declaration in the matching header, beside the neighbor you read.
   Put a callee in its own class file when the class is known.
   Put an unnamed callee beside its caller when no class file fits.
   Put the description and `// Address: 0xXXXXXXXX` above it, in the neighbor's style.
   Skip a declaration that already matches the listing.
   Done when the header has that comment, that address, and the declaration.

5. On **sketch**, write a replaceable body that is only a `/* Sketch: ... */` comment of readable C-like pseudocode (named fields, calls, branches).
   No verified C++ statements.
   No PowerPC assembly (mnemonics, register names, or instruction listings) in the sketch, changelog, progress, or docs — see `decomp/AGENTS.md`.
   Wrap the whole sketch (the `// Address:` line and the function) in `#if 0 // not a decomp slot until verified` … `#endif`.
   Leave the sketch in place; do not delete it.
   `gen.py` skips `#if 0` regions so sketch braces do not become decomp slots.
   No verify run.
   Skip a function that already has a sketch or a verified body.
   Changelog heading is `### Sketched`.
   Done when every tree function that needed a stub has that stub and tracking files in place.

6. On **declare**, stop after the declarations.
   Skip a function that already has a declaration.
   Changelog heading is `### Declared`.
   Done when every tree function that needed a declaration has it and tracking files in place.

7. On **decompile**, write the real body for each tree function that still needs one.
   Read each call, each load, each store, and each data address in the listing.
   Name each call target, or use `sub_` plus its address.
   Replace any existing sketch comment body with the verified C++.
   If the sketch sat under `#if 0`, remove that `#if 0` / `#endif` when the real body lands.
   Put the definition beside the neighbor, with the same address comment.
   Skip a function that already has a verified body.
   Done when every tree function that needed a body has that body in `decomp`.

8. On **decompile**, check each body you wrote.
   Run `python3 tools/verify/verify.py --src SOURCE -only ADDR -n 100 -seed 1` for that function.
   `SOURCE` is the file that holds the body.
   `ADDR` has no `0x`.
   A line that ends in `ok` means the return value, the changed bytes, and the calls match.
   Fix the body and run the command again when that line names a difference.
   When `tools/decomp_build/drop.txt` names this source, that `ok` line is the proof.
   When any written source is absent from `drop.txt`, prove those bodies in the decomp build as well.
   Refresh the list, translate the USA game, and build once after the tree:

   ```bash
   python3 tools/decomp_build/gen.py --out build/gen-decomp --drop tools/decomp_build/drop.txt
   python3 recomp/recomp.py game/usa-1.3.0/code/red-pro2.rpx build/gen-decomp --decomp-hooks build/gen-decomp/decomp_hooks.txt
   python3 tools/build/build.py --dir build/decomp-debug -- -DNSMBU_DECOMP=ON -DGEN_DIR=$PWD/build/gen-decomp
   ```

   Then compare the normal build and the decomp build:

   ```bash
   python3 tools/run/decomp_compare.py --funcs ADDR[,ADDR...] --exit-frame 600
   ```

   `ADDR` has no `0x`.
   Pass every written address whose source is absent from `drop.txt`.
   That command boots both binaries hidden and prints the first status difference.
   When the traces differ, name the first step that differs, fix the body, and run this step again.
   Done when every written body has a harness line that ends in `ok`, and the two boots match for every address whose source is absent from `drop.txt`.
   When one unit does not compile, or one command dies before a score line, name that result, keep the other tree functions, and finish the rest of the tree.

9. Leave the diff, the changelog bullets, and the progress update uncommitted.
   Changelog heading is `### Sketched`, `### Declared`, or `### Decompiled` by mode.
   Done when the final message lists every tree function with its address, symbol, and result, plus the declarations, changelog bullets, progress note, and the sketches or bodies you wrote.
