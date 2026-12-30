# Higher frame rates

Frame rate is under **Settings → Graphics → Frame rate**.

## Presets

| Choice | Behaviour |
| --- | --- |
| 30 fps | Two logic steps per picture so the game keeps its speed |
| 60 fps | The Wii U rate — one logic step per picture |
| 120, 144, 165, 240 fps | Extra pictures between fixed 60 Hz logic steps |
| Match display | Uses your monitor refresh rate; the setting shows the detected rate in parentheses (for example **Match display (120)**) |
| Frame rate delta time | One game step per picture at that same refresh rate |
| Custom | Any rate from 60 to 1000 |

Rates above 60, except **Frame rate delta time**, draw in-between pictures from the last two game poses.
That is smoother motion, not faster gameplay.
**Frame rate delta time** follows the display refresh rate and runs one game step for each picture.
The game keeps its original speed.
When the refresh rate is unknown, **Frame rate delta time** uses 60.
The frame-loop record is on [Frame rate delta time](frame-rate-delta-time.md).

The fps number is how fast pictures are drawn.
Your display may not show every frame when its refresh rate is lower.

`NSMBU_INTERP=0` keeps pictures at 60 fps even when a higher interpolation cap is selected.
`NSMBU_TRUE_FPS=1` starts **Frame rate delta time** for that run.

## Android heat guard

Higher rates work the device harder.
When Android reports that the device is close to overheating, in-between frames pause and the game stays at 60 fps until the device cools.

**Settings → Graphics → Heat guard** on Android:

| Setting | What it does |
| --- | --- |
| Normal (default) | Pauses in-between frames at the limit for your device kind |
| Relaxed | Waits longer before pausing |
| Off | Never pauses in-between frames for heat |

Relaxed and Off keep the higher rate longer, but a hot device may still slow down and stutter.

`NSMBU_HEAT_GUARD` sets Normal, Relaxed, or Off for one start.

## Android fastest cores

**Settings → Graphics → Keep off the fastest cores** is on Android.
It starts off.
The game then runs on the fastest cores.

Turn it on to leave those cores free.
The game runs on the next cores.
That can use less power.
On a device where those cores are too slow, you see fewer frames.

`NSMBU_AVOID_FASTEST_CORES` sets the choice for one start.
`1` turns it on.
`0` turns it off.
A set value is not saved.
