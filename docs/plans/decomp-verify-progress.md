# Decomp verify progress

Track which written `vendor/decomp` bodies match the plain recompile under `tools/verify`, and which still need work.
How to prove one function is in [Decompile one function](../developer/decomp.md).
The fuller compile plan is [A fuller decomp build](full-decomp-build.md).

## Gate

A written body is **harness-ok** when this command ends in `ok`:

```bash
flock /tmp/nsmbu-verify.lock python3 tools/verify/verify.py \
  --src vendor/decomp/src/FILE.cpp -only ADDR -n 100 -seed 1
```

When the source is **not** in `tools/decomp_build/drop.txt`, also compare normal and decomp boots with `NSMBU_DECOMP_FUNCS=ADDR`.
That second step is the **boot** column.
A source named in `drop.txt` stays on the recompiled body in the decomp build, so the harness line alone is the proof.

## Inventory (2026-12-16)

Recount with:

```bash
python3 tools/decomp/inventory.py
```

| Count | Meaning |
| --- | --- |
| ~2880 | Address declarations with no body |
| 90 | Address bodies (41 under `src/`, 49 header inlines) |
| 68 | Decomp-build hook slots |
| 14 | Bodies skipped (port hooks, duplicates, host compile fail) |

This page tracks the **41 `src/` bodies** first.
Header-only inlines are listed at the end as unchecked unless they fail a later pass.

## Status legend

| Status | Meaning |
| --- | --- |
| ok | `verify.py` scored `100/100` and ended in `ok` |
| mismatch | Score line present, not all inputs matched |
| error | No score line (compile, link, or guest fault) |
| blocked | Known harness or compile limit; body kept |
| unchecked | Not run in this pass yet |
| n/a | Boots not required (`drop.txt`) or not attempted |

## `src/` bodies

Harness batch 2026-12-16, plus follow-up fixes: **31 ok**, 1 mismatch, 3 error, 6 blocked (41 rows).
Raw TSV on this machine: `/tmp/nsmbu-verify-progress/results.tsv` (pre-follow-up).
Boot column still unchecked for non-drop sources.

| Address | Symbol | Source | drop | Harness | Boot | Notes |
| --- | --- | --- | --- | --- | --- | --- |
| `02029B9C` | `sub_02029B9C` | `src/scene/Scene_sub_02029B9C.cpp` | no | ok | unchecked |  |
| `024BAC50` | `sub_024BAC50` | `src/game/FieldGame.cpp` | no | ok | unchecked |  |
| `024BAD4C` | `FieldGameData::clearCheckPoint` | `src/game/FieldGame.cpp` | no | ok | unchecked |  |
| `024BADCC` | `FieldGameData::getCheckPointIndexIfMatches` | `src/game/FieldGame.cpp` | no | ok | unchecked |  |
| `024BADF4` | `FieldGameData::setCheckPoint` | `src/game/FieldGame.cpp` | no | ok | unchecked |  |
| `024BD86C` | `CourseTask::prepare` | `src/game/CourseTask.cpp` | yes | blocked | n/a | Guest null fault before score |
| `024C1B04` | `FieldGameData::FieldGameData` | `src/game/FieldGame.cpp` | no | mismatch | unchecked | 0/100 mem mismatch (host Bitfield/SafeArray ctor noise) |
| `024C1DF0` | `FieldGameData::sub_024C1DF0` | `src/game/FieldGame.cpp` | no | ok | unchecked |  |
| `024C1E8C` | `FieldGameData::sub_024C1E8C` | `src/game/FieldGame.cpp` | no | ok | unchecked |  |
| `024C1F50` | `FieldGameData::sub_024C1F50` | `src/game/FieldGame.cpp` | no | ok | unchecked |  |
| `024C1FC4` | `FieldGameData::sub_024C1FC4` | `src/game/FieldGame.cpp` | no | ok | unchecked |  |
| `024C203C` | `FieldGameData::setCoinNum` | `src/game/FieldGame.cpp` | no | ok | unchecked |  |
| `024C2044` | `FieldGameData::clearAllPlayerCoinNums` | `src/game/FieldGame.cpp` | no | ok | unchecked |  |
| `024C2230` | `FieldGameData::sub_024C2230` | `src/game/FieldGame.cpp` | no | error | unchecked | Guest fault at 0x1d (null CourseInfo path) |
| `024C27B8` | `sub_024C27B8` | `src/game/FieldPlayerData.cpp` | no | ok | unchecked |  |
| `024C41B4` | `sub_024C41B4` | `src/game/InfoStats.cpp` | no | ok | unchecked |  |
| `024D281C` | `CourseInfo::CourseInfo` | `src/game_info/CourseInfo.cpp` | no | ok | unchecked |  |
| `024D2904` | `CourseInfo::reset` | `src/game_info/CourseInfo.cpp` | no | ok | unchecked |  |
| `024D293C` | `CourseInfo::setNextWorldNo` | `src/game_info/CourseInfo.cpp` | no | ok | unchecked |  |
| `024D2954` | `CourseInfo::setNextCourseNo` | `src/game_info/CourseInfo.cpp` | no | ok | unchecked |  |
| `024D296C` | `CourseInfo::setNextFileNo` | `src/game_info/CourseInfo.cpp` | no | ok | unchecked |  |
| `024D2984` | `CourseInfo::setNextNextGotoNo` | `src/game_info/CourseInfo.cpp` | no | ok | unchecked |  |
| `024D299C` | `CourseInfo::setNextSceneEnterType` | `src/game_info/CourseInfo.cpp` | no | ok | unchecked |  |
| `024D29A4` | `CourseInfo::copyNextWorldNoAndCourseNo` | `src/game_info/CourseInfo.cpp` | no | ok | unchecked |  |
| `024D29B8` | `CourseInfo::applyNextFileGotoFromCourseData` | `src/game_info/CourseInfo.cpp` | no | ok | unchecked |  |
| `024D384C` | `sub_024D384C` | `src/game_info/CourseInfo.cpp` | no | ok | unchecked |  |
| `024D3888` | `CourseInfo::sub_024D3888` | `src/game_info/CourseInfo.cpp` | no | ok | unchecked |  |
| `024D3890` | `sub_024D3890` | `src/game_info/CourseInfo.cpp` | no | ok | unchecked |  |
| `024D38B4` | `CourseInfo::sub_024D38B4` | `src/game_info/CourseInfo.cpp` | no | ok | unchecked |  |
| `024D3918` | `sub_024D3918` | `src/game_info/CourseInfo.cpp` | no | ok | unchecked |  |
| `024D3928` | `CourseInfo::isStaffCredit` | `src/game_info/CourseInfo.cpp` | no | ok | unchecked |  |
| `024D3930` | `sub_024D3930` | `src/game_info/CourseInfo.cpp` | no | ok | unchecked |  |
| `024D3940` | `CourseInfo::isTitle` | `src/game_info/CourseInfo.cpp` | no | ok | unchecked |  |
| `02994164` | `Scene::setNextScene` | `src/scene/Scene.cpp` | yes | ok | n/a | Header aligned to pointer param |
| `029941D0` | `Scene::setCourse_Story` | `src/scene/Scene.cpp` | yes | blocked | n/a | Null FieldGame::sInstance |
| `029CF2D0` | `resetMainGameRunState` | `src/system/MainGame.cpp` | yes | blocked | n/a | Null MainGame unless image patched |
| `029CF590` | `copySaveRecordIntoMainGame` | `src/system/MainGame.cpp` | yes | blocked | n/a | Null MainGame |
| `029D3150` | `ResMgr::loadCourseResPack` | `src/system/ResMgr.cpp` | yes | blocked | n/a | Host compile fails (sead headers) |
| `029D7200` | `SaveMgr::writeDefaultPlayerCharacterTables` | `src/system/SaveMgr.cpp` | yes | error | n/a | FFL incomplete type + missing decls |
| `029D727C` | `SaveMgr::sanitizeRecord` | `src/system/SaveMgr.cpp` | yes | error | n/a | FFL incomplete type + missing decls |
| `029D7648` | `SaveMgr::applySaveFile` | `src/system/SaveMgr.cpp` | yes | blocked | n/a | Unmappable guest page 0 |

## Unblock work done this pass

Vendored headers drifted from bodies after the include tree was inlined.
Verify could not compile several units until these landed in `vendor/decomp`:

- Added `include/game_info/CourseInfo_guest_mem.h` (cpp already present).
- Restored missing `FieldGameData` / free-function declarations in `FieldGame.h`.
- Restored `CourseInfo::reset` and free course predicates in `CourseInfo.h`.
- Declared `sub_024C27B8` and `sub_024C41B4` on their headers.
- Stubbed `OSBlockSet` / `OSBlockMove` in `tools/verify/src/harness.cpp` so FieldGame links (sead `MemUtil` via `Bitfield`).
- Matched `Scene::setNextScene` header to the pointer parameter in the cpp body.
- Added FFL and vendored sead include paths in `tools/verify/verify.py` (SaveMgr still blocked on incomplete FFL types).

## Open harness failures

- `FieldGameData::FieldGameData` (`024C1B04`): host `SafeArray` / `Bitfield` runs `OSBlockSet` before the guest body, so mem diffs.
- `FieldGameData::sub_024C2230` (`024C2230`): guest fault at `0x1d` on a null CourseInfo path.
- `SaveMgr` helpers (`029D7200`, `029D727C`): FFL `FFLStoreData` incomplete under verify includes, and method decls drifted out of `SaveMgr.h`.

## Next

1. Fix or isolate the three open harness failures above.
2. For each harness-ok row whose source is not in `drop.txt`, run paired boots.
3. Score or document header inlines.
4. Keep `drop.txt` bodies blocked until autoglue or a stronger harness can score them ([decomp-autoglue.md](decomp-autoglue.md)).

## Header inlines (49)

Not batched yet.
Examples live under `include/bullet`, `include/map_obj`, `include/enemy`, and similar.
Treat them as unchecked until a unit pass covers that header.
