# Move one host package into Odin

The C++ `nsmbu` binary stays the process. The generated game stays the Clang library `gamecode`. An Odin body sits beside the C++ body. The C++ body still returns the result.

The generated C stays in Clang. Those functions use `musttail` from `runtime/include/ppc.h`. The scheduler, the guest memory map, write-watch, and `render::Backend` stay C++ until a later package.

Cross the language boundary with C types. In Odin that is `c.bool` and `u32`.

`NSMBU_ODIN=1` (`env::ODIN`) turns the compare on. Each compared call logs one line that starts with `[odin]`. The line lists the inputs and both results. With the variable unset, the Odin body does not run.

## Compare color_seed first

`gfx::seed_new_color_target` in `runtime/src/gfx/color_seed.h` returns the C++ result from `seed_new_color_target_cxx`. `runtime/odin/host/color_seed.odin` exports `gfx_seed_new_color_target`. `gfx::odin_compare_color_seed` calls both.

`runtime/src/gfx/metal/metal_surfaces.mm` is the only game caller. A Linux boot does not run this function. `color_seed_test` is the check.

A log line looks like this:

```text
[odin] seed_new_color_target forRendering=1 isDepth=0 slices=1 is2d=1 compressed=0 guest=1280 x 720 tex=1920 x 1080 cpp=1 odin=1 match
```

`match` means the two results are equal. `differ` means they are not. The caller still receives the C++ result.

CMake builds `runtime/odin/host` into one `libodin_host.a` when `odin` is on `PATH`. One archive keeps a single Odin runtime. A build without `odin` still compiles. `NSMBU_ODIN=1` then logs `odin=absent`.

Run the check:

```bash
ctest --test-dir build/debug --output-on-failure -R '^color_seed$'
```

The program prints `color_seed_test: all checks passed`. With `NSMBU_ODIN` unset, the check is quiet. The program then sets `NSMBU_ODIN=1` and expects eleven `[odin]` lines.

## Compared packages

These packages keep the C++ result and log both results when `NSMBU_ODIN=1`.

| Package | Check | Matches seen |
| --- | --- | --- |
| `seed_new_color_target` | `color_seed_test` | 11 |
| `clamp_res_scale`, `next_res_preset` | `res_presets_test` | 8 |
| `near_base`, `gamepad_target`, `factors` | `aspect_view_test` | 9 |
| `OutputSelect::parse`, `gamepad_audible`, `OutputSelect::update` | `audio_output_test` | 9 |

## Move the next pure packages

Use the same compare for each package. Keep the C++ result. Log both results under `[odin]` when `NSMBU_ODIN=1`.

1. `interp_pacing`.
2. Hooks that only read or write guest memory. Run a scripted boot after the check program passes.
3. The Vulkan backend, through the function table in `runtime/src/gfx/renderer.h`. The Metal `.mm` files stay C++.
