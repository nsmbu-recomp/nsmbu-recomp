# Run `just` to see commands. Pass game flags after `--` (see docs/developer/commands.md).

default:
    @just --list

[group('build')]
[doc('Debug game → build/debug/nsmbu')]
build *args:
    python3 tools/build/build.py {{ args }}

[group('build')]
[doc('Release game → build/release/nsmbu')]
release *args:
    python3 tools/build/build.py --release {{ args }}

[group('build')]
[doc('Regenerate build/gen from the active disc dump')]
recomp:
    python3 tools/disc/game_select.py --recomp

[group('run')]
[doc('Build if needed, then play (no extra perf env vars)')]
run *args:
    python3 tools/build/build.py
    python3 tools/run/launch.py --no-debug-env {{ args }}

[group('run')]
[doc('Start the game; e.g. just launch -- --open 1-1')]
launch *args:
    python3 tools/run/launch.py {{ args }}

[group('run')]
[doc('Play a course pad timeline (1-1, 2-1, or a .replay file); --uncapped skips the frame cap')]
replay *args:
    python3 tools/run/replay.py {{ args }}

[group('run')]
[doc('Save inputs to .tmp/replay/NAME.replay')]
record name *args:
    python3 tools/run/record.py {{ name }} {{ args }}

[group('game')]
[doc('List or pick a dump under game/')]
game *args:
    python3 tools/disc/game_select.py {{ args }}

[group('game')]
[doc('Extract code/content for the active dump')]
extract *args:
    python3 tools/disc/extract.py {{ args }}

[group('check')]
[doc('CTest on the debug build')]
test *args:
    ctest --test-dir build/debug --output-on-failure {{ args }}

[group('check')]
[doc('Linux installer / AppImage')]
installer *args:
    python3 tools/release/host_artifacts.py {{ args }}

[group('check')]
[doc('Build, install, and run on connected Android')]
android *args:
    python3 tools/android/apk.py {{ args }}

[group('dev')]
[doc('Decomp binary at build/decomp-debug/nsmbu')]
decomp *args:
    python3 tools/run/launch.py --decomp {{ args }}

[group('dev')]
[doc('Install nsmbu-agent on PATH (~/.local/bin)')]
install-agent *args:
    python3 tools/cli/install_agent.py {{ args }}

[group('dev')]
[doc('Issue #69 cloud banding repro at 1440p; leaves session cloud69 open')]
cloud69:
    python3 tools/cli/nsmbu_agent.py py -s cloud69 probes/cloud69/cloud_banding_69.py

