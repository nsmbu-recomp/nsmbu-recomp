# Progress and collectibles

Maps **save progress language** to `status()` fields and course visuals.
Map return behavior links to [map-play.md](../world/map-play.md).
Checkpoint bytes for developers are in [course.md](../../developer/course.md).

Sources: [NSMBU manual — saving](https://csassets.nintendo.com/noaext/image/private/t_KA_PDF_MIN/manual-WiiU-New_Super_Mario_Bros_U?_a=DATAg1AAZAA0).

## Checkpoints and midway

| Concept | Player meaning | Script field |
| --- | --- | --- |
| Midway flag (red **M**) | touch flag; respawn here after a life lost | `cp` ≥ `0` when set |
| No midway yet | start from beginning of course | `cp` = `-1` |
| `--open` / story enter | often no midway until you collect the flag | `cp` often `-1` on fresh open |

`status().cp` is the **checkpoint index** in the active course when the port can read it.
It is not the map node id.
Map nodes stay in `node_name` on the overworld ([levels.md](../world/levels.md#map-nodes)).

Directed open arms a story checkpoint for the pack so quit-to-map can match retail.
Details: [intro-skip.md](../../modding/intro-skip.md), [course.md](../../developer/course.md#opening-a-course).

## Star Coins

Three **Star Coins** per numbered stage (manual).
They persist in save data when collected.

| Player fact | Script note |
| --- | --- |
| Shiny coins in the level | no per-coin field in `status()` |
| All Star Coins in the game | unlocks **9-9** Follow That Shell! ([levels.md](../world/levels.md#world-9-superstar-road)) |
| Coin Battle / challenges | separate counters inside those modes |

Use screenshots or save-file checks for Star Coin regressions.
There is no `star_coins` in the scripting API.

## Coins, lives, and timer

| Concept | Script hook |
| --- | --- |
| Course coin counter | Cheats tab coin +/- buttons ([menus.md](../input/menus.md)) |
| Lives | Cheats **Infinite lives** or +/- buttons |
| Time limit | Cheats **Infinite time** or 999 / +/-100 |

`actors()` does not return coin or life totals.
Read the HUD from a screenshot when you need proof.

## Goal and course clear

Clearing a course returns you to the **world map**.
Towers and castles update save progress (manual).
Scripts use:

- `nsmbu.leave()` for instant exit without the goal pole animation.
- Pause quit flows in [map-play.md](../world/map-play.md) when map **pose** matters.

## Loading card banner

Full status may include `banner` as three bytes (for example `1 2 255`).
Those are glyph slots on the loading card.
`255` is blank.
Digits `1`–`5` are green number tiles.

Pair `banner` with `pack` and `entering` while a course transition runs.
See [scenes.md](../world/scenes.md#loading-card-banner).

## Quick Save

**Quick Save** on the map menu creates a **temporary** bookmark (manual).
Resuming clears that bookmark.
The port has no `quick_save` scripting command.
Regression coverage includes portable quick-save roundtrips in [automation.md](../../developer/automation.md) (`save-roundtrip`, `ctest -R portable_state`).

## What scripts usually assert

| Regression | Fields / evidence |
| --- | --- |
| Quit after `--open 1-2` | `node_name=W102`, `map_lock=0`, `map_x` ≈ `node_x` |
| Intro skip quit on `2-1` | `node_name=W201` after `leave()` |
| Inside course | `scene=CourseTask`, `course=1`, `pack` matches |

More rows: [script-checks.md](../script/script-checks.md).

## Related pages

| Topic | Page |
| --- | --- |
| Map pose after quit | [map-play.md](../world/map-play.md) |
| Pack names | [levels.md](../world/levels.md) |
| Cheats | [power-ups.md](../player/power-ups.md), [menus.md](../input/menus.md) |