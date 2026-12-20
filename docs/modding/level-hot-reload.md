# Level hot reload

Reload edited level files without quitting the process.
Addresses are USA v1.3.0 unless a section says otherwise.
Load path, cache lifetimes, and address tables stay in [course runtime](../developer/course.md).
This page is the product path for hot reload.
It also covers the Mods tab path that copies a stock level into a mod folder and opens that copy in Pyamoto.

## Capability check

There is enough decompiled and documented code to ship a **re-enter reload**.
Replace the pack on disk, leave the course, and enter the same pack again.
The course heap dies on leave, so archive holders drop and the next open reads fresh bytes.

There is not enough decomp for a safe **in-place** reload.
An in-place reload would rebuild tiles, collision, and actors while `AreaTask` stays live.
`CourseData` / `CourseDataFile` headers and a few getters exist.
The pack-side `courseN.bin` parse and the live feed into `AreaTask` / `Bg` are not matching bodies.
`AreaTask` is headers only (constructor, destructor, course-out requests).

## Phase 1: re-enter reload

First product target: full pack re-enter.
Primary file target: `Common/course_res_pack/<pack>.szs` and its inner `courseN.bin`.
Actor and tileset edits inside that pack rely on course-heap teardown.

Sequence:

1. Write the new `.szs` on disk, or point `mods::content` at a replacement path.
2. Leave the live course (`leave_course` / guest course-out).
3. Enter the same pack again (`Scene.load_pack` / directed open / `nsmbu.goto`).

Why this works with current code:

- Host file HLE does not cache pack bytes.
  A new guest open sees new disk bytes.
- Normal course exit destroys the course heap.
  That drop clears `ResHolder` entries and `mpCourseArchiveRes`.
- `ResMgr::loadCourseResPack`, `loadCourseResPackImpl_`, `unload`, and `isArchiveResLoaded` are decompiled in `decomp/src/system/ResMgr.cpp`.
- `CourseTask::prepare` calls `loadCourseResPack`.
- `Scene.load_pack` already leaves the live course and re-enters it.
- Scripting already has `leave_course` and pack open in `runtime/src/mods/sdk/nsmbu.cpp`.

Script surface for v1: `nsmbu.reload_pack()` in `tools/cli/nsmbu`.
The CLI form is `nsmbu-agent -s NAME place reload`.
It leaves the live course, waits until the course is gone, then `goto`s the same pack.
When omitted, it keeps `course_file` and `entrance` from status.
World position snap after re-enter stays a later nicety.
Smoke: `nsmbu-agent py -s reload reload/reload_smoke.py`.
Challenge mode and `ChallengeResCacheMgr` stay out of scope for v1.

## Phase 2: soft reload

Goal: reload inner `courseN.bin` / bgdat layers into live `CourseDataFile` slots, then rebuild Bg and MapActors without destroying `CourseTask`.

### Phase 2a (shipped)

`nsmbu.soft_reload()` re-enters the pack like `reload_pack`, then teleports Mario back to the pre-reload pose.
It still destroys `CourseTask` through leave/re-enter.
Use it when an edited `.szs` must load and Mario should stay near the edit point.
The same smoke covers this pose restore.

### Phase 2b (in-place, decomp-gated)

Host path: `nsmbu.soft_reload(inplace=True)` / guest cmd `soft_reload_inplace`.
The host code lives in `runtime/src/mods/hot_reloading/`.
It keeps `CourseTask` / `AreaTask` and runs:

1. `ActorMgr::destroy` (`0x020098A8`) on `0x101C30C8` (keeps players / mounted Yoshi)
2. `AreaTask::setLoopType` (`0x024B5B20`)
3. Free live `BgUnitTableMgr` flat mirrors (`+0x3B0`) and grid roots (`+0x40`) via heap free `0x029F1748`
4. Host-read `course_res_pack/<pack>.szs`, rebind the live course archive, and rebind each changed tileset or actor archive that is already loaded
5. `CourseData::loadRecordCourseFiles` (`0x0269A244`)
6. `BgUnitTableMgr::initialize` (`0x0268E888`) with the heap that owned a live flat (`0x02A0D45C`)
7. `BgTexMgr::initialize` (`0x02693A24`) when a `Pa*` tileset archive changed
8. `ActorCreateMgr::createForAreaEnter_` (`0x0200684C`) or `createForAreaEnterB_` (`0x02006F18`) when `CourseInfo+0x18 == 3`

Host hooks on those area-enter paths, on `ActorCreateMgr::update_` (`0x02007A5C`), and on `spawnFromMapActorData_` (`0x02004C84`) create MapObj actors first.
A ground enemy then snaps onto a platform whose MapActor row comes later in the course file.

Mid-session `ResMgr::loadCourseResPack` needs ~48 MiB free (outer SZS still resident) and fails on the live course heap, so Phase 2b rebinds the live archives from disk instead.
Retail packs nest `courseN.bin` and the bgdat layers under a pack-named inner SARC.
Pyamoto packs put those course files in the outer SARC, and `ResMgr` then keeps that outer archive as the live course archive.
Actor and tileset archives are views into that outer buffer.
A rebind writes the new outer bytes, then points each live inner archive at its new slice and loads any `ModelResource` again.
Retail packs still rewrite only a changed actor or tileset archive through the live `SharcArchiveRes`.
`clearTables_` / `buildLayerGrids_` overwrite slot pointers without freeing.
With `param == 0`, `clearTables_` resolves the current heap via `0x02A0D554` on HeapMgr `0x101E8040`; that is often null on the scripting `guest_call` thread, so alloc returns 0 and the zero-loop stores to EA 0.
Nested grid block buffers still leak until a grid dtor exists.
Smoke: `nsmbu-agent py -s terrainreload checks/level_mod_reload_terrain.py`.
A changed pack reload is `checks/level_mod_reload_inplace.py`.

Still open before a finished in-place product:

- Nested `BgUnitGrid` block-buffer free (top-level slots are freed; inner `0x200` cells still leak)
- `AreaTask` area reset or recreate paths
- Full mid-session `loadCourseResPack` when a large free heap is available
- `ChallengeResCacheMgr` behavior when a course archive stays on a cache heap

Do not call `ResMgr::loadCourseResPack` from a mod without the `setCourse_Story` → `CourseTask` path.

## Create a level mod

This path shipped.
Pyamoto is the editor.
The Mods tab creates an empty named mod folder.
**Add level** inside that mod copies stock packs into it, lists those levels, edits each copy in Pyamoto, and opens that course.

This path is for a desktop window.
Android and iOS hide **New mod**, **Add level**, **Edit Mod Metadata**, and the level **Edit** button.

### Mods tab controls

**Settings → Mods** has **New mod** beside **Open mods folder**.
**New mod** opens a dialog for **Name**, **Author**, **Version**, and **Description**.
**Create** writes an empty content package with those values and expands that row.
**Edit Mod Metadata** on that expanded mod reopens the dialog with the current values.
**Save** updates those fields and keeps the package `id`.

**Add level** sits under the list of levels in the expanded row.
The picker lists every `.szs` under `content/Common/course_res_pack` in the game folder that is not already in this mod.
Each row shows the pack token and the English name from [level and map names](../game/world/levels.md).
The first cut uses the active NSMBU dump on USA or Europe.
New Super Luigi U packs under `content/RDashRes` wait until that dump path is checked on a combo build.
**Add** copies that stock pack into the same folder.

### Folder the create step writes

Create writes the empty content folder.
Add copies the stock file.
Leave the dump file unchanged.

Example for a mod named **Level mod** with packs `1-1` and `1-2`:

```text
mods/level-mod/
  manifest.json
  content/Common/course_res_pack/1-1.szs
  content/Common/course_res_pack/1-2.szs
```

`manifest.json` uses `kind: content`, `format_version` 2, `content_dir` `content`, and `game_id` `nsmbu-usa`.
The `id` is a slug of the mod name, such as `level-mod`.
If that folder already exists, use `level-mod-2` and so on.
The copied `.szs` comes from the player's dump.
The repository and published packages never store that file.

If another enabled package already replaces the same guest path, add refuses and names the other package.

After the write, the new package is enabled, content remounts, and the Mods tab expands that row.

### Open the copy in Pyamoto

Launch Pyamoto with `-level` and the absolute path of the copied `.szs`.
Pyamoto reads that flag in `miyamoto/app.py` and calls `LoadLevel` on the path.

Resolve the editor in this order:

1. A saved Pyamoto path in settings (`pyamotoPath`).
2. `pyamoto` on `PATH`.
3. A desktop entry or AppImage the player already installed.

If none of those exist, keep the new mod and show the copied path.

Pyamoto still needs its own game path for tilesets.
The Mods tab leaves Pyamoto settings unchanged.

**Edit mod** starts off.
While it is off, each listed level shows only the pack token and English name.
Check **Edit mod** to show **Edit**, **Open**, and **Reload** on each listed level.
**Edit** opens the replacement `.szs` in the mod folder, not the stock dump file.
**Open** starts that course the same way `--open` does.

### What the expanded mod row shows

`packages::View` lists the indexed content paths.
When the player expands a content pack, each replaced `course_res_pack/<pack>.szs` shows as the pack token and English name.
**Add level** sits under that list on desktop.
Other replacement files stay in a short path list under those levels.
A graphics pack keeps its preset controls and does not grow a level list.

The Mods tab rescans about once a second while it is open.
After create, that scan shows the new row without a restart of the overlay.

## After Pyamoto saves

This remount and replacement-path loop shipped.
Host file opens already re-read bytes.
A mapped replacement path sees a Pyamoto save on the next guest open.

Shipped for this loop:

1. After create, enable, or disable of a content pack, the live content map remounts without quitting.
   `content::activate` accepts a new map after `deactivate`.
2. Phase 2b inject opens `mods::content::replacement` when that path is mapped, else the stock dump file.
   Phase 1 `reload_pack` and Phase 2a `soft_reload` re-enter through the guest file path, which already reads the replacement.

**Hot reload level on change** sits under **Edit mod** and starts off.
It shows only while **Edit mod** is on.
When that box is on and the live course is the pack that just changed, the Mods tab waits until that `.szs` stops changing.
Then it runs a Phase 2b in-place reload.
That reload keeps `CourseTask` and skips the world-map transition.
If the in-place reload fails, the live course stays on screen.
**Reload** leaves the live course and enters that pack again.
That reload keeps `course_file` and the entrance from the live course.
The world-map transition plays.
If Mario is on the world map, the next course enter is enough.

The restart banner stays only for graphics packs.

## Mods tab copy

The Mods tab strings in `tab_mods` and `package_controls` now use this list.
The author's own package description stays.

- Buttons **Open mods folder** and **New mod**.
- New mod dialog: **Name**, **Author**, **Version**, **Description**, **Create**, and **Cancel**.
- Edit mod dialog: the same fields, then **Save** and **Cancel**.
- Empty list: **No mods in the mods folder.**
- Content pack that replaces one or more levels, or an empty content pack: **Level files**.
- Other content pack: **Game files**.
- Graphics pack: **Graphics pack**.
- Row state: **Off**, **On**, or **Restart**.
- Expanded content pack: **Edit Mod Metadata**, then **Edit mod**, then **Hot reload level on change** while that box is on, then the replaced level names, then **Edit**, **Open**, and **Reload** on each level while **Edit mod** is on, then **Add level**.
- Restart line, only while a graphics change still needs it: **Restart to apply.**
- Restart button: **Restart**.

Importer fallback text in `runtime/src/mods/content.cpp` is `Imported local content replacement.` The `Cemu pack version` sentence is added only when `rules.txt` has a version and no description.
A title-id or missing-file error still names the fault.

## Failure modes

- `loadCourseResPackImpl_` skips an entry when `isArchiveResLoaded(entry.name)` is true.
  A holder on a persistent heap leaves a stale archive.
- `Profile::loadResource` loads `actor/<name>.szs`.
  An actor archive already loaded from the course pack wins on the same key.
- Mapped file bytes are re-read when the guest reopens the file.
  Content remount after create or enable is live.
- Title demo and other paths with no live `AreaTask` reject `leave_course`.
- Challenge cache can keep a course archive loaded across a leave that would clear a story course heap.

## Decomp work queue

Ordered against the Phase 2 gaps.
Facts and addresses live in [course runtime](../developer/course.md#decompilation-gaps) and [verify progress](../../decomp/docs/verify-progress.md).

1. `CourseTask` constructor, destructor, and prepare boundaries that own the course heap.
2. `AreaTask` constructor, destructor, and area reset paths.
3. Course heap ownership for archive holders and `CourseArchiveResHolder`.
4. Pack-side `courseN.bin` parse into `CourseDataFile` slots, and the feed at map/area setup.
5. Bg rebuild and MapActor spawn from those slots.
6. `ChallengeResCacheMgr` and any persistent `ResHolder` for an actor or tileset.
7. Confirm whether `ResMgr::unload` alone is enough when a holder survives outside the course heap.

A matching decompilation for stale holders across a normal story transition only becomes necessary if Phase 1 shows a stale archive after leave and re-enter.

## Out of scope

- A full level editor UI in the port.
  Pyamoto stays the editor.
- New Super Luigi U pack copies until a combo dump path is checked.
- Challenge mode and `ChallengeResCacheMgr`.
- Rewriting tiles while Midway or demo state is mid-transition.
- Finished in-place reload.
  Nested `BgUnitGrid` free, `AreaTask` reset, and `ResMgr::unload` stay in the Phase 2b list above.
