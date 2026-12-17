# Names for game functions

Every address in this repository is an address in USA v1.3.0 `red-pro2.rpx`.
An address is the canonical id of a function, a global, or an instruction site ([builds.md](builds.md)).
A name is easier to read and easier to talk about.
Add the name next to the address.
Do not replace the address with the name: the address stays the key in the hooks files and in the runtime.
`hooks.txt` and `hooks_*.txt` list the call sites the runtime replaces.
A regional rebuild shifts those addresses through the map in [builds.md](builds.md) and keeps the `f_XXXXXXXX` names.

## Where the names come from

| Tree | What it gives | Has addresses? |
| --- | --- | --- |
| `vendor/decomp/include` | Class and function names for USA v1.3.0 | Yes, an `Address:` value on each symbol |
| `vendor/decomp/src` | C++ source for part of the game | On decompiled functions only |
| `references/Cemu` | Emulator source for Cafe OS and GX2 | No |

Use `vendor/decomp/include` first.
It is the only tree that ties a name to an address.
Use `vendor/decomp/src` for the body of a function, the member order, and the layout, when the header has only a declaration.
Use `references/Cemu` for HLE behaviour, not for names.

`vendor/decomp` and `vendor/Nintendo-File-Formats` are submodules of this repository.
`vendor/decomp/include` and everything under `vendor/decomp/lib/` are ordinary source inside that submodule.
`vendor/fmt`, `vendor/imgui`, `vendor/xxHash`, and `vendor/metal-cpp` are submodules.
Run `git submodule update --init vendor/decomp` before a decomp build.
Pull upstream decomp or library changes with the `decomp-sync` skill (`tools/decomp/sync_upstream.py`).
Run `git submodule update --init vendor/fmt vendor/imgui vendor/xxHash vendor/metal-cpp` before a build.
The other trees here are gitignored local checkouts.
The trees below are not name sources.
Open one when the task is in that library.

| Tree | What it gives |
| --- | --- |
| `vendor/decomp/lib/sead` | The sead engine and the agl and nw_ptcl packages ([nsmbu/sead](https://github.com/nsmbu/sead)) |
| `vendor/decomp/lib/Eft` | NintendoWare Eft (particles) ([nsmbu/Eft](https://github.com/nsmbu/Eft)) |
| `vendor/decomp/lib/G3d` | NintendoWare G3d (3D) ([nsmbu/G3d](https://github.com/nsmbu/G3d)) |
| `vendor/decomp/lib/ffl` | The Wii U Face Library (Mii) ([nsmbu/FFL](https://github.com/nsmbu/FFL)) |
| `vendor/decomp/lib/Lyt` | Layout library ([nsmbu/Lyt](https://github.com/nsmbu/Lyt)) |
| `vendor/decomp/lib/Snd` | Sound library ([nsmbu/Snd](https://github.com/nsmbu/Snd)) |
| `vendor/decomp/lib/Sys` | System library ([nsmbu/Sys](https://github.com/nsmbu/Sys)) |
| `references/Eft` | Extra local checkout of Eft when you need a second tree |
| `references/G3d` | Extra local checkout of G3d |
| `references/Lyt` | Extra local checkout of Lyt |
| `references/Snd` | Extra local checkout of Snd |
| `references/Sys` | Extra local checkout of Sys |
| `vendor/Nintendo-File-Formats` | Nintendo file format notes |

`recomp/names.py` extracts addresses and names from `vendor/decomp/include` into gitignored `recomp/headers_names.txt`.
Run `python3 recomp/names.py` once after you clone or update the decomp submodule; `recomp.py` and `stubgen.py` read that file when present.
Refresh the file after a headers change with the same command.

## Read a name out of a header

A header gives the class in the file name or in the enclosing `class`, and the name from the declaration.
The address is in a comment next to the symbol.
The comment has three shapes.

| Shape | Where it appears |
| --- | --- |
| `Address: 0xADDR` on its own line, before the declaration | members and non-virtual methods |
| the symbol and `Address: 0xADDR` on one line | statics, and the singleton disposer block |
| `@par Address: 0xADDR` in a doxygen block | virtuals |

```cpp
// Address: 0x024BBF18
void incCoin(s32 num, s32 player_no);
```

So `0x024BBF18` is `CoinBattleScoreMgr::incCoin`.
The header also writes `Address: Deleted` for a symbol the linker removed.
That value is not an address.

The file gives the qualified name: `vendor/decomp/include/scene/Scene.h` is the class `Scene`.
A nested `class` in the file adds to the scope: in `vendor/decomp/include/scene/Scene.h`, the address `0x02994164` on the line before `bool setNextScene(...)` is `Scene::setNextScene`.

## The shapes we use

| Site | Shape | Example | Source of the shape |
| --- | --- | --- | --- |
| Generated C | `f_XXXXXXXX`, 8 uppercase hex digits | `f_02994164` | `recomp/recomp.py` names every function by its canonical address |
| Generated C comments | the header name in a `/* ... */` comment | `/* Scene::setNextScene */` | `recomp/names.py` builds `headers_names.txt` from `vendor/decomp/include`; `recomp.py` writes the name above the definition, next to the prototype in `funcs.h`, and at every call site of a named function |
| `recomp/hooks.txt` | `XXXXXXXX` for a function entry, `@XXXXXXXX` for an instruction site | `@022A79C4` | the recompiler reads this file |
| A hooked function | `hook_XXXXXXXX` in the runtime, `f_XXXXXXXX_orig` for the game code | `hook_02994164` | `f_` plus the same digits |
| Runtime code and data | `GC(0xXXXXXXXX)` for code, `GD(0xXXXXXXXX)` for data | `GC(0x02994164)` | [runtime/include/guest_addr.h](../../runtime/include/guest_addr.h) |
| A runtime constant | a `kName` constant that holds the address | `kSetNextScene = GC(0x02994164)` | [runtime/src/mods/sdk/nsmbu.cpp](../../runtime/src/mods/sdk/nsmbu.cpp) |

`GC` and `GD` are the identity for the USA build.
They stay in the code so a later regional build can shift the address through that build's map.
Keep the canonical USA address inside `GC` and `GD`, and give the constant a name.

## Name an address

1. Take the digits of `f_XXXXXXXX`, `hook_XXXXXXXX`, or `XXXXXXXX`, and search the headers:

   ```sh
   grep -rn "0x02994164" vendor/decomp/include
   ```

   Without a checkout, generate or search the local extract:

   ```sh
   python3 recomp/names.py
   grep "02994164" recomp/headers_names.txt
   ```

2. Read the class and the symbol from the hit.
   `0x02994164` is `Scene::setNextScene`.
3. Write the name next to the address:
   - in a hooks file, after `#`:

     ```
     02994164  # Scene::setNextScene: log every scene transition with args
     ```

   - in the runtime, as the name of the `GC`/`GD` constant, or as a comment on the hook.
4. Search `vendor/decomp` for the same class when the header has a declaration only:

   ```sh
   grep -rn "Scene::setNextScene" vendor/decomp/src
   ```

5. When no tree has the symbol, keep the address and write what the site does.
   A guessed name is worse than an address.

## Name to address

`vendor/decomp/include` also works in the other direction.
Search the name and read the `Address:` value:

```sh
grep -rn "setNextScene" vendor/decomp/include
```

## Addresses used in this repository that have a header name

| Address | Name | Used as |
| --- | --- | --- |
| `0x02009954` | `ActorMgr::createLater` | `kActorMgrCreateLater`, mod API |
| `0x0202930C` | `sead::TTaskFactory<BootScene>` | `kCreatorBoot`, boot scene factory |
| `0x0202B51C` | `sead::TTaskFactory<TitleScene>` | `kCreatorTitle`, scene phase probe |
| `0x0202B61C` | `sead::TTaskFactory<MenuScene>` | `kCreatorMenu`, save-slot menu task |
| `0x0202B86C` | `sead::TTaskFactory<CourseSelectTask>` | `kCreatorCourseSelect`, scene phase probe |
| `0x024C11F4` | `sead::TTaskFactory<ChallengeSelectScene>` | `kCreatorSaveSelect`, time-attack scene |
| `0x0297AC48` | `BootScene::BootScene` (ctor) | boot task body |
| `0x0297C5D8` | `MenuScene::MenuScene` (ctor) | menu task body |
| `0x0297D268` | `MenuScene::enterFileState` | `kAppEnterFileState`, intro skip |
| `0x0297D58C` | `MenuScene::enterChallengeSelectState` | time-attack state enter (not intro skip) |
| `0x0297D5A8` | `MenuScene::openChallengeSelect` | state `0x1022C184` initialize; requests `ChallengeSelectScene` |
| `0x0297EC3C` | `MenuScene::confirmFile` | `kAppConfirmFile`, story vs challenge |
| `0x029872BC` | save continue into `CourseSelectTask` | `kOpenFirstSave`, intro skip |
| `0x029D7648` | apply a save file onto `MainGame` | `kApplySaveFile`, intro skip |
| `0x029D714C` | `SaveMgr` write `header.last_file` | pairs with the apply in native callers |
| `0x029D727C` | sanitize a save record (clamp fields) | called by the apply |
| `0x029D7200` | write default player character/color tables | called by the apply |
| `0x024C2230` | map-entry setup from `FieldGameData` | called by the apply |
| `0x024C203C` | `FieldGameData` write coin count (`+0x134`) | called by the apply |
| `0x024C1FC4` | reorder player entries so the entry characters match the record bytes (+0x10..0x13) | called by the apply |
| `0x029CF2D0` | reset `MainGame` run state (new game) | called by the apply |
| `0x029CF590` | copy record player/Mii setup into `MainGame` | called by the apply |
| `0x029D6E8C` | `SaveMgr` init savedata to defaults | load error epilogue |
| `0x029D914C` | `SaveMgr` load `save://rp_savedata.dat` | state 1 |
| `0x029D94C4` | `SaveMgr` add elapsed play time | after load |
| `0x029D9560` | `SaveMgr` save `save://rp_savedata.dat` | state 2 |
| `0x029D97BC` | `SaveMgr` load `save://rp_challenge_replay%02d.dat` | state 3 |
| `0x029D994C` | `SaveMgr` save `save://rp_challenge_replay%02d.dat` | state 4 |
| `0x029D6F54` | `SaveMgr::clearPersonalSavedata` | zero the 8-byte personal buffer |
| `0x029D8264` | `SaveMgr::setPersonalSavedataVersion` | store version byte |
| `0x029D82D4` | `SaveMgr::startReadPersonalSavedata` | state 5 kicker |
| `0x029D8394` | `SaveMgr::startWritePersonalSavedata` | state 6 kicker |
| `0x029D9ABC` | `SaveMgr::normalizePersonalSavedataVersion` | clamp version ≤ 2 after load |
| `0x029D9AD8` | `SaveMgr::readPersonalSavedata` | state 5 body |
| `0x029D9CBC` | `SaveMgr::writePersonalSavedata` | state 6 body |
| `0x029D9E30` | `SaveMgr` state dispatch | states 1..6 |
| `0x02699394` | `CourseData` static pool pre-clean (build path runs before the ctor) | below `CourseData::instance` |
| `0x0269972C` | `CourseDataFile` block-table fill from image data (drives the 0x3B8 pool with block ranges) | parses `course%d.bin` |
| `0x02699AD4` | `CourseData` load one pack entry at `r3` from mgr at `0x101E7D94`; name `course/course%d.bin` (index + 1) | per-slot |
| `0x0269A1B0` | `CourseData::instance` create; singleton `0x101EB048` / alias `0x101EB04C` | value valid only after `loadRecordCourseFiles` |
| `0x0269A144` | `CourseData` ctor entry (prologue guess shared with the loader fast path) | slow path build |
| `0x0269A244` | `CourseData::loadRecordCourseFiles` loop the four save-device slots | per world-course |
| `0x0269A2DC` | `CourseData::getFile(index)`: null-safe pure getter, index clamp < 4 | used by map boot |
| `0x029CB390` | world-map boot: pack name, mgr record lookup, `CourseData` fill | custom-courses consumers |
| `0x024BDEF0` | mid-`CourseTask::prepare` pack/file load (not MapActor spawn) | consumers |
| `0x101C30C0` | `ActorCreateMgr::sInstance` (beside `ActorMgr` `0x101C30C8`) | MapActor spawn |
| `0x02007A5C` | `ActorCreateMgr` per-frame / update (AreaTask calc) | MapActor spawn |
| `0x0200684C` | `ActorCreateMgr` area-enter spawn path A | MapActor spawn |
| `0x02006F18` | `ActorCreateMgr` area-enter spawn path B | MapActor spawn |
| `0x02004C84` | spawn one actor from `MapActorData` | MapActor spawn |
| `0x02004EC4` | MapActor box/region walk → spawn-one | MapActor spawn |
| `f_029D3150` | pack loader keyed by `world-course` name through the personal savedata mgr | course open (`load_pack`) |
| `0x029E2924` | verify a `SaveData` block CRC trailer | all loads |
| `0x029E2994` | recompute and store a `SaveData` block CRC trailer | all saves |
| `0x029F19C4` | CRC32 over a block (poly `0xEDB88320`) | CRC helpers |
| `0x0298A300` | file-select task state enter, page 1 (pane `0x29`) | boot popup |
| `0x0298A33C` | file-select task state execute, page 1 | boot popup decide |
| `0x0298A3F8` | file-select task state: kick `SaveMgr` write | boot popup |
| `0x0298A404` | file-select task state: wait `SaveMgr` write done | boot popup |
| `0x0298A428` | file-select task state enter, page 2 (pane `0x2A`) | boot popup |
| `0x0298A464` | file-select task state execute, page 2 | boot popup decide |
| `0x0298A524` | task state: request the file-select task factory | flow side |
| `0x0297F3CC` | `ChallengeSelectScene::ChallengeSelectScene` (ctor) | time-attack scene body |
| `0x024CD904` | `SubjectMgr::clearSubject` | clears `mMode` |
| `0x024CE594` | `SubjectMgr::selectSaveFile` | sets `mSelectedFile` and `mMode` |
| `0x022A7760` | `DistantViewMgr::calcView_` | the site `@022A79C4` sits inside it |
| `0x024BBE40` | `CoinBattleScoreMgr::createInstance` | not used here; shape example |
| `0x02994164` | `Scene::setNextScene` | `hook_02994164`, `kSetNextScene`, mod API |
| `0x029941D0` | `Scene::setCourse_Story` | `kSetCourseStory`, mod API |
| `0x101C30C8` | `ActorMgr::sInstance` | `kActorMgrSingleton`, mod API |
| `0x101CC96C` | `CourseSelectTask::sInstance` | `kCourseSelectInstance`, mod API |
| `0x101D15F0` | `CourseTask::sInstance` | `kCourseTaskInstance`, mod API |
| `0x101D15F4` | `CourseTimer::sInstance` | `kCourseTimerSingleton`, mod API |
| `0x101D1604` | `FieldGame::sInstance` | `kFieldGameSingleton`, mod API |
| `0x101D1874` | `SubjectMgr::sInstance` | `kSubjectMgr`, mod API |
| `0x101E6994` | `PlayerMgr::sInstance` | `kPlayerMgrSingleton`, mod API |
| `0x101E7B28` | `Scene::sInstance` | `kSceneSingleton`, mod API |
| `0x101E7DA4` | `SaveMgr::sInstance` | `kSaveMgr`, intro skip |
| `0x101E9CC0` | `Actor::getRuntimeTypeInfoStatic()::typeInfo` | `kTypeInfoActor`, mod API |
| `0x101ED8DC` | `Profile::sProfileList` | `kProfileList`, mod API |

The headers do not name every address this repository uses.
`0x029872BC` has no header name.
The table records that address as the save continue handler.
The remaining hooks are `02ACD218`, `024D752C`, and `@022A79C4`.
The remaining runtime addresses are `kCreatorFlow`, `kCreatorFileSelect`, `kCreatorMap`, `kCreatorCourseTask`, `kFaderBusy`, the save state functions, and the interpolation probes.
Give the rest a name when a tree gains the symbol.

## Offsets

An offset constant in the runtime comes from a class layout, not from an address.
Take the member order from `vendor/decomp/include` or `vendor/decomp/src` and add the base class size.
`CourseTimer` has a `SEAD_SINGLETON_DISPOSER` base of 0x10 bytes, then these members:

| Offset | Member |
| --- | --- |
| `0x10` | `mFreezeTime` |
| `0x14` | `mTime` |
| `0x18` | `mBeginTime` |
| `0x1C` | `mIsHurryUp` |
| `0x1D` | `mStopTimerInfo` |
| `0x1E` | `mBonusTime` |

So `kTimerTime = 0x14` is `CourseTimer::mTime`.
A `static_assert(sizeof(X) == 0xNN)` in the header confirms the layout.

`SubjectMgr` ends at `0x1E84`.
`kSubjectModeOff = 0x1E7F` is `SubjectMgr::mMode`.
`kSubjectFileOff = 0x1E7E` is `SubjectMgr::mSelectedFile`.
`kSubjectModeOff = 0x1E7F` is `SubjectMgr::mMode`.
`0x024CE594` stores the chosen save file in `mSelectedFile` when it sets `mMode` to active.
