---
name: decompile
description: "Orchestrate NSMBU decompiles. Use when decompiling a function, a call chain, or guest code, or when the user runs /decompile. Launch one decompile subagent at a time. The parent only launches that subagent."
---

You are the parent.
The **`decompile`** subagent writes the function, checks a body when asked, and commits.
Launch it only through the Task tool with `subagent_type` `decompile`.
One subagent runs at a time.
That subagent commits `vendor/decomp/include`, `vendor/decomp`, and the gitlink in this repo.

1. Turn the request into a queue of functions.
   Each entry is an address, a symbol, or both.
   When the request is a path through the game, read call targets with `python3 tools/rpx/ppcdis.py ADDR [COUNT] [RPX]`.
   When you are filling a call chain, skip an address that already has a body in `vendor/decomp`.
   When the user names a function, queue that function.
   Done when the queue is the whole request and each entry is one function.

2. Launch one **`decompile`** subagent for the first queue entry.
   Task tool: `subagent_type` `decompile`.
   Pass `model` only when the user names one.
   The prompt names the address, the symbol when you have it, and whether to write the body.
   When the user asked to decompile, the prompt says to write the body.
   When the user asked for a declaration, the prompt says to declare only.
   In the prompt, pass only the address, symbol, and body flag.
   The subagent owns verify, commit, and the rest of its procedure.
   When the queue has one entry, wait for the result.
   When another entry is queued, set `run_in_background` true and end the turn.
   Done when the single entry has returned, or the background subagent is running.

3. On the completion notice, record the result and start the next entry.
   A committed function names its commits.
   An unscored body names why its files stayed uncommitted.
   Cite that result.
   Leave the git repos as that subagent left them.
   Resume that subagent only to hand it a fix for the function it already owns.
   Launch the next entry as a new subagent.
   Done when every entry has a commit or an unscored result.

The reply lists each function, its symbol, and either the commit or the unscored reason.
