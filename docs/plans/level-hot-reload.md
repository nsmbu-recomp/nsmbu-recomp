# Level hot reload

Reload edited level files without quitting the process.
Addresses are USA v1.3.0 unless a section says otherwise.
Load path, cache lifetimes, and address tables stay in [course runtime](../developer/course.md).
This page is the product path for hot reload.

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
Smoke: `nsmbu-agent py -s reload reload/reload_pack_smoke.py`.
Challenge mode and `ChallengeResCacheMgr` stay out of scope for v1.

## Phase 2: soft reload

Goal: reload inner `courseN.bin` / bgdat layers into live `CourseDataFile` slots, then rebuild Bg and MapActors without destroying `CourseTask`.

### Phase 2a (shipped)

`nsmbu.soft_reload()` re-enters the pack like `reload_pack`, then teleports Mario back to the pre-reload pose.
It still destroys `CourseTask` through leave/re-enter.
Use it when an edited `.szs` must load and Mario should stay near the edit point.
Smoke: `nsmbu-agent py -s softreload reload/soft_reload_smoke.py`.

### Phase 2b (in-place, decomp-gated)

Host path: `nsmbu.soft_reload(inplace=True)` / guest cmd `soft_reload_inplace`.
It keeps `CourseTask` / `AreaTask` and runs:

1. Host-read `course_res_pack/<pack>.szs`, Yaz0+SARC extract `course/courseN.bin`, `guest_alloc` on the Bg flat-owning heap, `CourseDataFile::parse` (`0x0269972C`) per slot
2. `ActorMgr::destroy` (`0x020098A8`) on `0x101C30C8` (keeps players / mounted Yoshi)
3. `AreaTask::setLoopType` (`0x024B5B20`)
4. Free live `BgUnitTableMgr` flat mirrors (`+0x3B0`) and grid roots (`+0x40`) via heap free `0x029F1748`
5. `BgUnitTableMgr::initialize` (`0x0268E888`) with the heap that owned a live flat (`0x02A0D45C`)
6. `ActorCreateMgr::createForAreaEnter_` (`0x0200684C`) or `createForAreaEnterB_` (`0x02006F18`) when `CourseInfo+0x18 == 3`

Mid-session `ResMgr::loadCourseResPack` needs ~48 MiB free (outer SZS still resident) and fails on the live course heap, so Phase 2b injects `courseN.bin` from disk instead.
Retail packs nest those bins under a pack-named inner SARC; some edited packs put `course/courseN.bin` at the outer root.
`clearTables_` / `buildLayerGrids_` overwrite slot pointers without freeing.
With `param == 0`, `clearTables_` resolves the current heap via `0x02A0D554` on HeapMgr `0x101E8040`; that is often null on the scripting `guest_call` thread, so alloc returns 0 and the zero-loop stores to EA 0.
Nested grid block buffers still leak until a grid dtor exists.
Nested ResMgr tree holders and bgdat layers may stay stale when `isArchiveResLoaded` is true.
Smoke: `nsmbu-agent py -s softreload2b reload/soft_reload_inplace_smoke.py`.
Modified-pack demo: `nsmbu-agent py -s reloadmod reload/soft_reload_modified_demo.py`.

Still open before a finished in-place product:

- Nested `BgUnitGrid` block-buffer free (top-level slots are freed; inner `0x200` cells still leak)
- `AreaTask` area reset or recreate paths
- Explicit `ResMgr::unload` (`0x029D3D48`) / `remove` (`0x029D3FE4`) for nested pack keys / bgdat that stay in the tree
- Full mid-session `loadCourseResPack` when a large free heap is available
- `ChallengeResCacheMgr` behavior when a course archive stays on a cache heap

Do not call `ResMgr::loadCourseResPack` from a mod without the `setCourse_Story` → `CourseTask` path.

## Failure modes

- `loadCourseResPackImpl_` skips an entry when `isArchiveResLoaded(entry.name)` is true.
  A holder on a persistent heap leaves a stale archive.
- `Profile::loadResource` loads `actor/<name>.szs`.
  An actor archive already loaded from the course pack wins on the same key.
- `mods::content` fixes replacement paths for the nsmbu.
  Mapped file bytes are re-read when the guest reopens the file.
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
- Installing Cemu file-replacement packs through the Mods tab.
- Rewriting tiles while Midway or demo state is mid-transition.
- Implementation code on this docs pass.
  This page is the design record for a later coding task.
