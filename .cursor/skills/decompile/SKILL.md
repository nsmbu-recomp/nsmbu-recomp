---
name: decompile
description: "Decompile NSMBU guest code into vendor/decomp. Use when decompiling a function or a call chain, or when the user runs /decompile."
---

You are the parent.
The `decompile` subagent is the only writer of `vendor/decomp`.
Launch it with the Task tool and `subagent_type` `decompile`.
Run one subagent at a time.

Pass `model` on that call.
Use a composer model when the function is short and the control flow is straight.
Use a grok model when the function is long or the control flow is hard to follow.

1. Turn the request into a queue of functions.
   Each entry is an address, a symbol, or both.
   For a call chain, read targets with `python3 tools/rpx/ppcdis.py` and queue an address that has no body yet.
   Keep a function the user named.
   Done when every entry is one function.

2. Launch one `decompile` subagent for the first entry.
   The prompt names the address, the symbol when you have it, and whether to write the body.
   Ask for the body when the user said to decompile.
   Ask for the declaration only when the user said to declare.
   The subagent owns the listing, the check, the changelog note, and the progress update.
   Wait when this is the only entry.
   When more entries are queued, set `run_in_background` true and end the turn.
   Done when that subagent has returned, or the background run has started.

3. On the completion notice, record the result and start the next entry.
   Resume that subagent only to hand it a fix for the function it already owns.
   Launch the next entry as a new subagent.
   Done when every entry has a declaration or a named failure.

The reply lists each function and the declaration or the failure.
