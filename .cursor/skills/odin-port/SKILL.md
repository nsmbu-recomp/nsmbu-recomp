---
name: odin-port
description: "Port one NSMBU host function to Odin at a time and prove it agrees with C++. Use when porting a host function to Odin, when the user says one function at a time, spawn a Composer subagent for an Odin compare, or runs /odin-port. NSMBU_ODIN=1 logs DIFFER. NSMBU_ODIN_ONLY=1 returns Odin."
---

# Odin host port

The C++ body returns the result until `NSMBU_ODIN_ONLY=1`. The Odin body is a shadow compare until that variable is set. Read `docs/developer/odin-port.md` for the functions already compared.

Port one function, prove it, then port the next. The parent runs the proof. A converted function whose proof has not passed stays uncommitted.

## One function

1. Name the next pure function that an existing host test already calls.
   Done when the function and that test binary are named.

2. Spawn one Composer subagent. Task type `generalPurpose`, model `composer-2.5`. Wait until it finishes.
   Tell it to port only that function:
   - Rename the C++ body to `*_cxx`. When `env::ODIN_ONLY.enabled()` (`NSMBU_ODIN_ONLY` set and non-zero) and the export is linked, return the Odin result and skip the C++ body. When the export is absent, call `env::odin_only_note_fallback()` and return the C++ result. When `env::ODIN.enabled()` (`NSMBU_ODIN` set and non-zero) and `NSMBU_ODIN_ONLY` is off, return the C++ result and call the compare.
   - Add the proc to `runtime/odin/host/` in `package host` with `@(export)`. Cross the boundary with C types (`c.bool`, `c.int`, `u32`, `f32`, `cstring`). Check a `cstring` for nil before `string(s)`. A non-finite float is `math.is_nan` or `math.is_inf`.
   - The compare `.cpp` declares `log_msg`. Under `#if NSMBU_HAS_ODIN` it calls the export. Log only a disagreement, as `[odin] DIFFER <name>` plus the inputs and both results. Agreement logs nothing. When the Odin body runs for `NSMBU_ODIN_ONLY`, log `[odin] ONLY <name>` once for that body. Floats agree within `1e-5`. Integers and bools agree exactly.
   - Extend that function's test. The test defines `log_msg` into a vector. Clear `NSMBU_ODIN` and `NSMBU_ODIN_ONLY` for the checks that already exist. Then set `NSMBU_ODIN=1`, call the function, and require the vector empty. Then clear `NSMBU_ODIN`, set `NSMBU_ODIN_ONLY=1`, set `env::odin_only_fallback_count()` to 0, call the function, and require every log line to start with `[odin] ONLY `, at least one such line, and the count still 0.
   - Leave CMake, the build, and git alone. Leave every other function alone.
   Done when those files exist for this function only.

3. Link the compare from the parent.
   Add the new `.cpp` to `nsmbu_link_odin_host` in `cmake/Odin.cmake`.
   Link that same `.cpp` into the test with `nsmbu_link_odin_unit`.
   Odin stays one archive, `runtime/odin/host` to `libodin_host.a`. A second Odin archive duplicates the Odin runtime and the `nsmbu` link fails.
   Done when `nsmbu` and the test each list that `.cpp` once.

4. Rebuild `build/debug` for that test and for `nsmbu`.
   Run the test with `NSMBU_ODIN` unset in the shell. The test sets the variable itself.
   Done when the test exits 0. Stderr from the compare pass has no line that starts with `[odin]`. The only pass may log `[odin] ONLY <name>`.
   A `[odin] DIFFER` line means this function failed. Fix it and run step 4 again before the next function.

5. Add the function and its test to the table in `docs/developer/odin-port.md`.
   Done when the table names both.
   Go back to step 1 for the next function.

Commit only when the user asks. The proof in step 4 is part of that commit. Skip the changelog. This change is developer-facing.
