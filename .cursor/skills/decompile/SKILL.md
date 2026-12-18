---
name: decompile
description: "Decompile or sketch NSMBU guest code into decomp. Use when exploring a function, sketching, declaring, or decompiling a body, when matching symbols, asserts, or RPX xrefs, when the user asks to sync upstream into decomp, or when a verified body should run in the decomp build (NSMBU_DECOMP)."
---

You are the parent.
The `decompile` subagent is the only writer of decomp functions.

For inventory, `drop.txt` planning, symbol matching, or RPX xrefs, follow [Decomp tools](references/decomp-tools.md).
When the user asks to pull upstream into `decomp`, follow [Upstream sync](references/decomp-sync.md).
When a verified body should run in the game, or the user names `NSMBU_DECOMP` or a decomp function list, follow [Decomp build](references/decomp-build.md).
Those requests skip the function queue below.

Launch the `decompile` subagent with the Task tool and `subagent_type` `decompile`.
Run one subagent at a time.

Pass `model` on that call.
Start every entry on a composer model.
Swap that entry to a grok model only when composer has failed twice on it, or one composer attempt has run longer than 10 minutes without a completion result.
Prefer composer for every first attempt, length and control-flow shape do not choose the model.

## Mode

Pick one mode before you queue work.

| Mode | When | Subagent writes |
| --- | --- | --- |
| **sketch** | Exploring, RE, "what is this", or no explicit ask for a verified body | Declaration plus a replaceable C-like `/* Sketch: ... */` body under `#if 0` (no assembly, see `decomp/AGENTS.md`). No verify. |
| **declare** | User asked only to declare | Declaration only. |
| **decompile** | User asked to decompile, write the body, or replace a sketch with real C++ | Declaration and verified C++ body. |

Default is **sketch** when the user is exploring guest behavior and has not asked for a verified body.
A later "decompile this" or "write the real C++" run is **decompile** and replaces the sketch.

While exploring (before or without a subagent), put the same pseudocode into the matching developer doc when the topic is a file or call chain, not only a single address.
That doc sketch is the map.
The `decomp` sketch is the replaceable stub.

1. Turn the request into a queue of functions.
   Each entry is an address, a symbol, or both, plus the mode.
   For a call chain, read targets with `python3 tools/rpx/ppcdis.py` and queue an address that has no body yet.
   Keep a function the user named.
   Done when every entry is one function and one mode.

2. Launch one `decompile` subagent for the first entry.
   The prompt names the address, the symbol when you have it, and the mode (`sketch`, `declare`, or `decompile`).
   The subagent owns the listing, the changelog note, and the progress update.
   On **decompile**, it also owns the verify check.
   Wait when this is the only entry.
   When more entries are queued, set `run_in_background` true and end the turn.
   Done when that subagent has returned, or the background run has started.

3. On the completion notice, record the result and start the next entry.
   Resume that subagent only to hand it a fix for the function it already owns (same model).
   When the composer swap rule fires, launch a new `decompile` subagent on that same entry with a grok model.
   Launch the next entry as a new subagent.
   Done when every entry has a sketch, a declaration, a body, or a named failure.

The reply lists each function and the sketch, declaration, body, or failure.
