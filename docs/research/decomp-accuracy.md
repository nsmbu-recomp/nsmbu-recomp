# Decomp accuracy

The C++ in `vendor/decomp` matches the original PowerPC when the harness result ends in `ok`.
You get that result by running the harness again.
A short function also lets you match the listing to the C++.
Addresses in the examples are USA 1.3.0.
The harness reads the active game executable.

## What an ok line compares

`tools/verify/verify.py` runs two copies of one function on the same inputs.
One copy is the plain recompile of the original instructions.
The other copy is the C++ body.
The harness uses 100 inputs from seed 1.
Guest memory comes from the active game image.
The first run writes `build/gen-verify` and `build/verify/image.bin` when those files are missing.

A result line that ends in `ok` means three things match on every input:

- The return value.
- Each changed guest byte outside the stack frame.
- Each call target, plus registers r3 and r4.

```text
024D37A0  isCourseSelectCourseNo                    100/100        0/0      0/0  ok
```

The score `100/100` counts those generated inputs.
The two `0/0` columns stay empty.
Recorded taps and coverage checks are absent from this repo.
Ignore those two columns.

If the line shows `return`, `call`, `mem`, or `trap`, run the same command with `-v`.
Read the difference.

## Check a short function

1. Disassemble the function.

```bash
python3 tools/rpx/ppcdis.py 024D293C 16
```

2. Read `CourseInfo::setNextWorldNo` at `0x024D293C` in `vendor/decomp/src/game_info/CourseInfo.cpp`.
   The function returns when the next world byte differs from the current world byte.
   Otherwise it stores the new world byte.
   That is the full function.
   Match each instruction in the listing to that C++.

3. Run the harness.

```bash
python3 tools/verify/verify.py --src vendor/decomp/src/game_info/CourseInfo.cpp -only 024D293C -n 100 -seed 1
```

Confirm that the line ends in `ok`.

A short function with an `ok` line is the strongest check on this page.
The listing, the C++, and the original instructions agree.

## Check a long function

A long function is too large for a confident reading.
Run the same harness command with that function's source file and address.
An `ok` line is the proof this harness can give.

If `tools/decomp_build/drop.txt` omits that source, the decomp build can run the C++ in the game.
`just decomp-compare` logs each status difference while both boots run.
Pass `--funcs` with that address.
The boot steps for one build are in [Decompile one function](../developer/decomp.md).

If `drop.txt` names that source, the game keeps the recompiled function.
The `ok` line is then the only automated proof.
`Scene.cpp`, `SaveMgr.cpp`, `CourseTask.cpp`, and `MainGame.cpp` are in that list.
The default build omits `vendor/decomp`.
The game you play runs the recompiled instructions.

## What an ok line leaves out

The harness checks one function alone.
Callees stay mocked.

It compares r3 and r4 at each call.
It ignores r5 through r10.
It ignores float arguments at the call.

With the harness stack pointer, it ignores a band of stores.
That band runs from 64 KB below the stack pointer through 8 bytes above it.

Float inputs are the integers from -10 through 10.
When both results are Inf or NaN, the harness counts them as equal.

One hundred inputs from one seed leave other game states unchecked.

A long function with an `ok` line matches the watched effects on those 100 inputs.
That check covers the return value, the stores, and the first two call arguments.

## A run that stops before a score

A store to a page the harness cannot map stops the run before a score.
The message is `verify: cannot mirror guest memory`.
Loads below `0x10000` use a side buffer.
Stores still try to map that page.
A body that stores through a null guest pointer hits that stop.

The verify image has 0 at `FieldGame` (`0x101D1604`) and at `CourseInfo` (`0x101D18EC`).
`SaveMgr::applySaveFile` and `Scene::setCourse_Story` read those words.
Those two functions then store through the result.
`CourseTask::prepare` walks other live guest pointers from the image.

When a store uses address 0, the harness stops.
Do not treat a commit as a score.
The harness must print `ok`.

## Compare the two builds while they run

`just decomp-compare` starts the recompiled game and the decomp build together.
Both boots are hidden.
Both write one status line on every logic step.
The tool writes each difference to the terminal and to `diverge.log` as soon as both boots have that step.

Set `NSMBU_EXIT_AT_FRAME`, or pass `--exit-frame`.
`NSMBU_PRESS` and `NSMBU_STICK` go to both boots.
`--funcs 024D293C` turns that address on for the decomp boot.
`NSMBU_DECOMP_FUNCS` does the same when you export it.
With neither one set, every decomp slot stays on.
`NSMBU_DECOMP=none` leaves every decomp slot off.

```bash
NSMBU_EXIT_AT_FRAME=1800 just decomp-compare --funcs 024D293C
```

The tool prints the run directory on the first line.
That directory holds `diverge.log`, both status files, and both game logs.
A difference is a logic step where one of these fields differs:

- The scene.
- The map flag.
- The course flag.
- The pack.
- The player position.

The log names the step and both values.
A step that only one boot writes is a difference too.
The tool exits 0 when both boots exit 0 and the log has no differences.

This compare watches the logic-step status.
It does not compare every store.
The harness still does that check on generated inputs.
