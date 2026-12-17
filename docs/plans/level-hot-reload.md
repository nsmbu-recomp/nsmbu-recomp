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
- `ResMgr::loadCourseResPack`, `loadCourseResPackImpl_`, `unload`, and `isArchiveResLoaded` are decompiled in `vendor/decomp/src/system/ResMgr.cpp`.
- `CourseTask::prepare` calls `loadCourseResPack`.
- `Scene.load_pack` already leaves the live course and re-enters it.
- Scripting already has `leave_course` and pack open in `runtime/src/mods/sdk/nsmbu.cpp`.

Script surface for v1: `session.reload_pack()` in `tools/scripting/nsmbu`.
It leaves the live course, waits until the course is gone, then `goto`s the same pack.
When omitted, it keeps `course_file` and `entrance` from status.
World position snap after re-enter stays a later nicety.
Smoke: `python tools/scripting/reload_pack_smoke.py -s reload`.
Challenge mode and `ChallengeResCacheMgr` stay out of scope for v1.

## Phase 2: soft reload

Soft reload is decomp-gated.
Goal: reload inner `courseN.bin` / bgdat layers into live `CourseDataFile` slots, then rebuild Bg and MapActors without destroying `CourseTask`.

Required symbols before coding Phase 2:

- `AreaTask` area reset or recreate paths
- Bg unit rebuild from course blocks
- MapActor spawn from `CourseDataFile::cBlock_MapActor`
- Explicit `ResMgr::unload` for pack keys that survive a partial reload
- `ChallengeResCacheMgr` behavior when a course archive stays on a cache heap

Until those bodies exist, treat soft reload as research only.
Do not call `ResMgr::loadCourseResPack` from a mod without the `setCourse_Story` → `CourseTask` path.

## Failure modes

- `loadCourseResPackImpl_` skips an entry when `isArchiveResLoaded(entry.name)` is true.
  A holder on a persistent heap leaves a stale archive.
- `Profile::loadResource` loads `actor/<name>.szs`.
  An actor archive already loaded from the course pack wins on the same key.
- `mods::content` fixes replacement paths for the session.
  Mapped file bytes are re-read when the guest reopens the file.
- Title demo and other paths with no live `AreaTask` reject `leave_course`.
- Challenge cache can keep a course archive loaded across a leave that would clear a story course heap.

## Decomp work queue

Ordered against the Phase 2 gaps.
Facts and addresses live in [course runtime](../developer/course.md#decompilation-gaps) and [verify progress](../../vendor/decomp/docs/verify-progress.md).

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
