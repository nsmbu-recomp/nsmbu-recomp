# Overworld play

Maps **world-map actions** to `status`, `ui()`, and saved scripts.
Node ids are in [levels.md](levels.md#map-nodes).
Scene names are in [scenes.md](scenes.md).

Sources: [NSMBU manual — Quick Save and map](https://csassets.nintendo.com/noaext/image/private/t_KA_PDF_MIN/manual-WiiU-New_Super_Mario_Bros_U?_a=DATAg1AAZAA0); [Gematsu — world map](https://www.gematsu.com/2012/10/new-super-mario-bros-us-modes-and-features-detailed) (named worlds, secret paths).

## Read the map in a script

`print(nsmbu.status())` prints a short line.
Read map fields from the status object:

```python
st = nsmbu.status()
print(st.node_name, st.map_x, st.map_lock)
```

`nsmbu.wait_map` waits until `map` is set and `node_name` is present.

| Field | Player meaning |
| --- | --- |
| `map` | `1` on the overworld |
| `node_name` | stop id (`W102`, `W1T0`, …) |
| `map_x`, `map_y` | Mario position |
| `node_x`, `node_y` | node anchor |
| `map_lock` | `1` when the stick cannot move Mario |
| `map_players` | active player count on the map |

**Standing on a course node** usually means `map_lock=0` and `map_x` close to `node_x`.
`map_exit_open.py` compares these after a pause quit from `--open 1-2` and expects node **W102**.

Directed open can show `scene=Map` while `course=1` and `pack` already name a loading course.
Wait for `CourseSelect` or stable map fields before you judge overworld screenshots.
See [scenes.md](scenes.md).

## Enter a course from the map

Scripts normally skip walking the map and use:

```python
nsmbu.open("1-1")
# or
nsmbu.goto("1-1")
```

To simulate retail flow, boot to the map (`goto("map")`), read `node_name`, then enter from the node with stick + **A** (not documented step-by-step here; prefer `goto` for checks).

## Quit a course to the map

| Method | Script | Player path |
| --- | --- | --- |
| Fast exit | `nsmbu.leave()` | no pause menu |
| Full pause quit | `map_exit_walk.py` then `map_exit_open.py` | Plus → Quit → OK |
| Intro-skip regression | playtest `replay-bug-1` | open `2-1`, `leave()`, land on **W201** |

`leave()` is what many automated tests use.
Pause walks capture UI timing and map pose for `--open` quit parity.

Pass `-s exitmatch` when you run the exit scripts.
Pack **`1-2`** is the course they open.
Notes: [developer/commands.md](../../developer/commands.md).

## Map View zoom

Retail **Map View** zooms the overworld and shows **Hide Posts**.
Toggle with **L** on the map.

| Step | Player action | Script hint |
| --- | --- | --- |
| Open zoom | **L** | `nsmbu.press("L")` |
| Leave zoom | **B** (on-screen) or second **L** on some binds | `press("L")` again or `press("B")` |
| Re-open | **L** again | used in `map_view_exit.py` |

Saved check:

```bash
nsmbu-agent py -s mapview checks/map_view_exit.py
```

Screenshots go under the system temp `nsmbu-recomp/map-view-exit/` folder.
The script presses **A** through boot until `node_name` appears, then exercises **L**.

Stuck zoom or a drifting camera were fixed in release **0.15.0** (Map View **L** / **B**).
When writing new scripts, prefer **B** to leave zoom if a second **L** does not clear it.

## Map start menu

The overworld **start** menu (item houses, **Quick Save**, **Number of Players**, optional **Settings**) appears from the map pause sheet.
`nsmbu.ui()` lists button rows while that guest menu is open.

**Quick Save** is a temporary bookmark on the map (manual).
The port does not expose a dedicated `quick_save` scripting command.
Use pause + UI navigation only if you are reproducing that flow by hand.

**Settings** in the map menu opens the port overlay when the map Settings shortcut is enabled in builds that ship it.

## `--open` and map return

`--open W-C` skips walking from the map start to the course.
When you quit back to the map, the runtime tries to place Mario on the **course node** for that pack (tower doors, header text, `map_lock`).

Regression pack **`1-2`** → node **`W102`**, header **Acorn Plains-2 / Tilted Tunnel**.
See [script-checks.md](../script/script-checks.md) and [intro-skip.md](../../modding/intro-skip.md).

## Related pages

| Topic | Page |
| --- | --- |
| Which node is `2-1`? | [levels.md](levels.md) |
| Input for pause quit | [controllers-and-input.md](../input/controllers-and-input.md) |
| Save file for `--open` | [players-and-saves.md](../player/players-and-saves.md) |
