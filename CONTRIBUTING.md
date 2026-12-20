# Contributing

The last merge from `upstream/main` is commit `defb89f21607345e2e97b2c145a071a3f362640c`.

These commands are for a source checkout.
Players use a [release](README.md#install).

Install CMake 3.20 or newer, Python 3, and Clang.
Build and launch with `just build` and `just launch` (`just` lists every recipe).
A live agent session uses the `scripting` skill and the `nsmbu-agent` skill.
One-shot control is `python3 tools/cli/nsmbu_agent.py -s NAME`.
`just install-agent` writes `nsmbu-agent` to `~/.local/bin`.
A multi-step check is a Python file that imports `nsmbu` from `tools/cli/nsmbu`.
Run it with `nsmbu-agent py -s NAME FILE`.
Keep `tools/scripting/` for golden repros and e2e checks.

Put your dump in `game/`.
The file layout is in [game/README.md](game/README.md).
Initialize the build submodules before the first build: `git submodule update --init vendor/fmt vendor/imgui vendor/xxHash vendor/metal-cpp`.

Build and launch are in [docs/developer/commands.md](docs/developer/commands.md).

When `game/code/red-pro2.rpx` is newer than the generated code, the build runs the recompiler.
When that file is absent, the build uses stubs so the tree can link.

`python3 tools/run/launch.py` sets `NSMBU_PROFILE`, `NSMBU_VK_STATS`, and `NSMBU_SYNC_STATS` when those variables are unset.
`just run` passes `--no-debug-env` and does not set them.

Build notes and the upstream base are in [docs/developer/course.md](docs/developer/course.md).
Changes are in [CHANGELOG.md](CHANGELOG.md).
