# Game flow and status fields

Use this page when a script must wait for a screen or read flags from `nsmbu.status()`.
Pack names are in [levels.md](levels.md).
Menu clicks are in [menus.md](../input/menus.md).

## Two ways to ask where you are

| Question | Read first |
| --- | --- |
| Which level file is loaded or loading? | `pack`, then `entering` |
| Which app scene is running? | `scene` |
| Is gameplay on the overworld? | `map` and `node_name` |
| Is gameplay inside a course? | `course` and `pack` |

`print(nsmbu.status())` prints a short line.
The status object still carries map and course fields such as `area`, `node_name`, `map_x`, `banner`, and `course_file`.

## Scene names

`scene` comes from the game's scene creator id.
It names the top-level mode, not the pause overlay.

| `scene` | You see |
| --- | --- |
| `Boot` | startup before the first interactive screen |
| `Flow` | transitional flow (short bridge between major modes) |
| `Title` | title screen |
| `FileSelect` | pick Mario, Luigi, or Toads |
| `SaveSelect` | pick one of three save files |
| `Menu` | in-game pause menu (Plus on Wii U, or equivalent) |
| `Map` | overworld map **or** overworld scene while a course is still starting |
| `CourseSelect` | overworld after a course exit, with course-select logic active |
| `CourseTask` | inside a playable course |

On a directed `--open` boot, `scene` can stay `Map` while `course=1` and `pack` already name the target course.
`nsmbu.wait_course` accepts that Map case when `area` and `course` are set and Mario is standing (`abs(x) > 50`, `y < -200`).
Read `pack` and take screenshots only after the course is playable unless you mean to capture loading.
Details are in [course runtime](../../developer/course.md#opening-a-course).

## Course and map flags

| Field | Type | Meaning |
| --- | --- | --- |
| `course` | bool | `1` when `CourseTask` is active |
| `map` | bool | `1` when course-select / overworld state is active |
| `pack` | string | current pack token from `CourseInfo`, for example `1-2` |
| `entering` | string | next pack when it differs from `pack` during a transition |
| `file` | int | active save file index when known (`0` = first file) |
| `cp` | int | checkpoint index in the course (`-1` when none) |
| `area` | bool | `AreaTask` mounted; not the script `area=` course-file number |

A stable in-level check is `scene == "CourseTask"` and `course` and `pack` match the level you opened.
Script kwargs `area=3` pick `course3.bin`; status `area` true only means a sub-level is live.
See [areas-and-entrances.md](areas-and-entrances.md#status-fields-do-not-confuse-names).

## Overworld-only fields

Present when `map` is true and the port can read map state.

| Field | Meaning |
| --- | --- |
| `node_name` | map node id, for example `W102` (see [levels.md](levels.md#map-nodes)) |
| `node_x`, `node_y` | node position on the map layout |
| `map_x`, `map_y` | player position on the map |
| `node_x` vs `map_x` | equal when Mario stands on the node center |
| `map_lock` | `1` when the stick cannot move Mario on the map |
| `map_players` | player count on the map |
| `map_title` | internal title id for the map header |
| `world` | save world index (0 = world 1) |
| `node` | save node index |

## Loading card banner

| Field | Meaning |
| --- | --- |
| `banner` | three bytes as text, for example `1 2 255` |

Each byte is a glyph slot on the loading card.
`1` through `5` are digit glyphs.
`255` (`0xFF`) is blank.
The sentence beside the digits uses world and course tags in the game; see [course runtime](../../developer/course.md#worldcourse-text).

## Player position

| Field | Meaning |
| --- | --- |
| `player` | `{x, y, z}` in the course or `none` when unknown |
| `frame` | TV frame counter |
| `step` | guest step counter |

Use `player` for movement checks inside a level.
`nsmbu.teleport(x, y, z)` snaps to those coordinates; see [scripting.md](../script/scripting.md#teleport-in-a-course).
On the map, prefer `status().map_x` and `status().map_y`.

## Wait recipes

### Cold boot to title

```bash
nsmbu-agent py -s boot checks/wait_scene.py -- Title
```

### Open a course and wait until playable

```python
import nsmbu

nsmbu.open("1-1")
nsmbu.wait_course(pack="1-1")
```

```bash
nsmbu-agent -s play wait course --pack 1-1
```

`wait` raises `GameError` when the TV frame and the guest step stop, when the screen stays unchanged off a boot or a course load, when a `nsmbu.fail_when` pred matches, or when its budget ends.
Register death and other wasteful exits up front with `nsmbu.fail_when(nsmbu.left_course, "mario died")`.
Shorten the still-screen timer with `nsmbu.watch(quiet=5)`.
The budget is 90 seconds unless the call passes `timeout`.
`wait_scene.py` uses a 180 second budget for the same check after `open` already passed `1-1`.

### On the overworld after quit

Expect `scene` in (`Map`, `CourseSelect`), `map=1`, `course=0`, and a `node_name` on the course you left.
`nsmbu.wait_map` waits until `map` is set and `node_name` is present.
`nsmbu.reach_map` opens the game and presses A through the menus until that wait succeeds.
`map_exit_walk.py` and `map_exit_open.py` document pause-to-map timing.
[map-play.md](map-play.md) and [script-checks.md](../script/script-checks.md) list the expected nodes.

### Skip the pause menu

`nsmbu.leave()` requests a course exit without Plus → Quit → OK.
Use [menus.md](../input/menus.md) when you need the same path a player uses.

## Pause and start menus (in-game UI)

Course pause is usually `scene=Menu` while the pause sheet is up.
`nsmbu.ui()` reports layout rows from the guest pause and map menus.

| `ui()` field | Meaning |
| --- | --- |
| `overlay` | port Settings overlay open |
| `menu` | guest menu open (pause or map start menu) |
| `cursor` | highlighted button index |
| `buttons[]` | `name`, `selected`, optional normalized `x0`…`y1` |

Button `name` strings come from the game (USA English on the canonical dump).
Saved quit scripts assume pause opens on **Plus**, the cursor moves to **Quit**, then **A**, then the map prompt highlights **Cancel** until **Right** selects **OK**.
See `tools/scripting/checks/map_exit_open.py`.

The overworld **start menu** (optional **Settings** tile) uses the same `ui()` probe when `map_menu_settings` is enabled in the port.
Names such as **Settings** appear in `buttons[].name`.

## Scene vs place keywords

`nsmbu.goto("map")` loads the overworld.
It does not set `scene` by itself; poll until `map` is true.
`nsmbu.goto("1-1")` loads a pack like `--open`.
Pair `goto` with the waits above.

Place keywords are listed in [scripting.md](../script/scripting.md#jump-without-restarting).
