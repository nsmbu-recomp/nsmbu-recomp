# Script with gameplay names

Use a pack token when you mean a level file.
Use a place keyword when you mean a menu or the overworld.
Full API detail is in the [scripting skill](../../../.cursor/skills/scripting/SKILL.md) and [commands.md](../../developer/commands.md).
One-shot live control is `python3 tools/cli/nsmbu_agent.py` ([nsmbu-agent skill](../../../.cursor/skills/nsmbu-agent/SKILL.md)).
`just install-agent` writes `nsmbu-agent` to `~/.local/bin`.

| Topic | Page |
| --- | --- |
| Level names | [levels.md](../world/levels.md) |
| Sub-areas and entrances | [areas-and-entrances.md](../world/areas-and-entrances.md) |
| Status and scenes | [scenes.md](../world/scenes.md) |
| Mario forms | [power-ups.md](../player/power-ups.md) |
| Settings and pause UI | [menus.md](../input/menus.md) |
| Save files and players | [players-and-saves.md](../player/players-and-saves.md) |
| Buttons and sticks | [controllers-and-input.md](../input/controllers-and-input.md) |
| World map actions | [map-play.md](../world/map-play.md) |
| Existing check scripts | [script-checks.md](script-checks.md) |
| Challenge / side modes | [modes.md](../modes/README.md) |
| Midway and Star Coins | [progress.md](../modes/progress.md) |
| Combo / Luigi U dump | [luigi-u.md](../modes/luigi-u.md) |
| Ultrawide captures | [layouts.md](../presentation/layouts.md) |
| Actor `profile=` ids | [actors.md](../player/actors.md), `nsmbu.profile_name` |

## Open a course

```python
import nsmbu

session = nsmbu.session("play")
session.open("1-1")
# Or: python tools/scripting/wait_scene.py -s play CourseTask 1-1
print(session.status().pack)  # 1-1
```

```python
import nsmbu

nsmbu.open("1-1")
print(nsmbu.status().pack)  # 1-1
```

Launch from the shell with the same token:

```bash
python tools/scripting/status.py -s play 1-1
python3 tools/cli/nsmbu_agent.py -s play session start --open 1-1
nsmbu run -- --open 1-1
```

`1-1` is [Acorn Plains Way](../world/levels.md#world-1-acorn-plains).
Pick any pack from [levels.md](../world/levels.md).

### Area and entrance

A pack can ship up to four area files (`course1.bin` … `course4.bin`) and many **NextGoto** entrances per file.
Pass `area` (1–4) and `entrance` (NextGoto id) to start inside one of them:

```python
session.open("8-43", area=3, entrance=11)   # cold boot
session.goto("8-43", area=3, entrance=11)   # already listening
```

Shell form for the game binary:

```bash
nsmbu run -- --open 8-43 --area 3 --entrance 11
```

`area` alone is invalid.
`entrance` without `area` uses `course1.bin`.
Full tables (including every `8-43` area and entrance), status-field naming, and boss-entrance caveats are in [areas-and-entrances.md](../world/areas-and-entrances.md).

## Jump without restarting

When the debug game is already listening on a session, move in place:

```python
session.goto("2-1")   # Stone-Eye Zone
session.goto("map")   # overworld for the current save file
session.goto("title")
```

`goto` accepts:

| Place | Meaning |
| --- | --- |
| `title` | title screen |
| `file` or `fileselect` | file-select menu |
| `map` or `courseselect` | overworld for the active Mario save file (`--save` on launch; default file 1) |
| `<pack>` | story course, for example `5-37` for The Mighty Cannonship |

Optional kwargs `area` and `entrance` match `open` above.

Unknown strings must parse as a pack `world-course`.
Both numbers are decimal.
World is `1` through `9` for story archives.

## Reload a pack (leave and re-enter)

After you replace `course_res_pack/<pack>.szs` on disk, reload without quitting the process:

```python
session.reload_pack()                 # current status.pack
session.reload_pack("1-1")            # explicit pack
session.reload_pack(area=2, entrance=5)
```

That is Phase 1 hot reload: leave the course, wait until it is gone, then `goto` the pack again.
Host file opens see the new bytes.
Course-heap teardown drops archive holders.
When `area` / `entrance` are omitted, the call keeps `course_file` and `entrance` from status.
Smoke: `python tools/scripting/reload_pack_smoke.py -s reload`.

Phase 2a restores Mario's world pose after that re-enter:

```python
session.soft_reload()
```

Phase 2b keeps `CourseTask` and reloads the live course pack in place:

```python
session.soft_reload(inplace=True)
```

It host-injects `courseN.bin` from the live `course_res_pack/<pack>.szs`, destroys non-player actors, rebuilds Bg tables, and re-runs MapActor area-enter.
Nested ResMgr tree holders and bgdat layers may stay stale.
Smoke: `python tools/scripting/soft_reload_inplace_smoke.py -s softreload2b`.
Modified-pack demo: `python tools/scripting/soft_reload_modified_demo.py -s reloadmod`.
Design notes: [level hot reload](../../plans/level-hot-reload.md).

## Teleport in a course

Snap Mario to world coordinates from `status().player`:

```python
session.teleport(1000, -200)       # keep current z
session.teleport(1000, -200, 0)    # set x, y, z
```

Turn on **Noclip** before a mid-air snap so gravity does not drop him.
Full API notes are in the [scripting skill](../../../.cursor/skills/scripting/SKILL.md).

## Read where you are

```python
s = nsmbu.status()
# frame, step, scene, course, map, pack, player

full = nsmbu.exchange({"cmd": "status"})
# adds node_name, map_lock, map_x, node_x, map_players on the map
```

See [scenes.md](../world/scenes.md) for every `scene` value, map fields, and wait recipes.

Match `pack` before you trust a screenshot.
A directed open can keep `scene=Map` while the course loads; see [course runtime](../../developer/course.md#opening-a-course).

## Save file index on open

Default directed open uses save **file 1** (first profile icon).
Pass `--save` for files 2 or 3:

```bash
nsmbu run -- --open 1-2 --save 2
```

This is separate from save-state slot numbers `1` through `5`.

## Leave a course

`nsmbu.leave()` exits to the map without walking the pause menu.
Saved menu walks are `tools/scripting/map_exit_walk.py` and `map_exit_open.py`.
See [map-play.md](../world/map-play.md) and [script-checks.md](script-checks.md).

## Name lookup

1. Start from player words ("world 2 tower", "Lemmy castle").
2. Find the pack in [levels.md](../world/levels.md).
3. Pass that token to `open`, `goto`, or `--open`.

Example: "Tilted Tunnel" is pack `1-2`, map node `W102`, file `course_res_pack/1-2.szs`.
