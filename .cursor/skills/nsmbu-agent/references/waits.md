# Waits

A named wait ends when the goal is met, the game freezes, the screen stops changing, or a registered fail fires.
The CLI waits use the same stall and no-progress timers as `nsmbu.wait`.
Exit 0 means the goal happened.

`frame` and `step` that stay still for 20 seconds raise `stalled`.
Scene, pack, entering, course, and map that stay still for 12 seconds raise `no progress`.
Boot, Flow, an empty scene, a set `entering` value, and Map or CourseSelect with `course` set keep that 12 second timer paused.
`timeout` is the backstop.

## Named waits

| Command | Ready when | Default timeout |
| --- | --- | --- |
| `wait scene SCENE` | `scene` matches, and `pack` when `--pack` is set | 180 |
| `wait course` | course is live and Mario is standing | 180 |
| `wait map` | `map` is set and `node_name` is present | 180 |
| `wait player` | the player snapshot is standing | 30 |
| `wait frames N` | the TV frame counter advances by N | 30 |
| `wait overlay` | the settings overlay is open | 10 |

`wait scene CourseTask --pack 1-1` needs that scene name.
A directed `session start --open 1-1` can keep `scene=Map` after the course is playable.
`wait course --pack 1-1` succeeds in that case.
`wait scene CourseTask` can time out on the same boot.

`wait course` accepts `CourseTask` or `Map` when `area` and `course` are set and Mario is standing.
Standing means `abs(x) > 50` and `y < -200`.
Player `z` can stay at 3000 while he is already on the floor.

`wait map --node W101` waits for that node name.
Ordinary world-map nodes are `W` plus the world digit and a two-digit course.
`W101` is pack `1-1`.

`wait overlay NAME --checked 1` waits until that control is present and checked.
The still-screen timer is off for this wait, because the overlay can sit while the game keeps drawing.

`wait frames N` counts TV frames.
The Python API also has `nsmbu.wait_step(N)` for guest steps.
The CLI has no `wait step` command.

## Fail fast

End a one-shot check on a named wait.
End a multi-step file on that wait, or on `nsmbu.check`.

Register death and wrong-pack fails in a multi-step file before the wait:

```python
nsmbu.fail_when(nsmbu.left_course, "mario died")
nsmbu.fail_when(nsmbu.left_pack("1-1"), "left 1-1")
nsmbu.watch(quiet=5)
```

`nsmbu.left_course` is true on Map or CourseSelect with `course` off.
That is death or a course quit.
`nsmbu.no_player` is true when the player snapshot is missing in a live course.
`nsmbu.clear_fails()` drops the registered preds.
`wait`, `check`, and `pulse` all honor them.
`nsmbu.watch(quiet=5)` shortens the still-screen timer for later waits and for pulse.
Pass `quiet=None` on one call, or `nsmbu.watch(quiet=None)`, when a load must sit until `timeout`.

`nsmbu.wait(ready)` polls `status()` until `ready` returns true.
`timeout` is 90 seconds unless the call sets another one.
`nsmbu.check(ready)` reads `status()` once and raises `GameError` when the goal is already missed.

Pass `progress` when the goal is a map node or an actor and those screen fields stay still.
`progress` is a function of the status object.
Call `nsmbu.pulse(status)` inside a custom loop so a frozen frame, a still screen (when watch quiet is set), or a fail_when pred still raises.
`still=True` also raises when the screen stays still, with the same boot and course-load pause as `wait`.
Let that `GameError` leave the loop.

Run a long command under `timeout` set to that budget plus 15 seconds.

```bash
timeout 105 nsmbu-agent py -s play checks/check.py
```

Ask the tool to wait 20 seconds, then read the output.
A new line means the run is moving: wait another 20 seconds, until `timeout` stops it.
Fifteen seconds with no new line means the run is stuck: stop that process.
Report that exit status and stop.

Read `status get` before you judge a screenshot.
