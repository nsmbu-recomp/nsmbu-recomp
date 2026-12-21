# Course runtime

Addresses are USA v1.3.0 unless a section says otherwise.

[Port](#port) through [Recompile](#recompile) is the upstream base and the build.
[Opening a course](#opening-a-course) through [Exit from the course](#exit-from-the-course) is a direct open.
[Course data files](#course-data-files) through [Decompilation gaps](#decompilation-gaps) is how a level file is loaded.

## Port

Use this commit as the last upstream recomp commit merged into this tree.

Repository: the upstream recompilation project, linked in the fork note in [README.md](../../README.md).

Branch: `main`

Commit: `defb89f21607345e2e97b2c145a071a3f362640c`

Subject: `Recompiler: mulli, mullw and neg without signed overflow in the generated C (#82)`

Author date: Fri Oct 9 11:22:57 2026 +0200

The remote name in this clone is `upstream`.

The next update is one merge, not a rebase.

Follow `.agents/skills/upstream-merge/SKILL.md`.

## What you can reuse

The upstream port and NSMBU are both Wii U titles.

`recomp/recomp.py` turns one RPX into C.

`runtime/` implements Cafe OS calls and GX2 on Vulkan.

On Linux the build uses Vulkan.

The executable name in the runtime is `red-pro2.rpx`.

That file is `code/red-pro2.rpx` in the NSMBU filesystem.

The public headers in `decomp/include` match NSMBU v1.3.0.

Each function comment in those headers has a guest address.
[names.md](names.md) maps those names and addresses to the names the port uses.

## Fork leftovers

These parts still need NSMBU-specific work.

- Language packs and many mods still follow upstream Cemu pack folder names.
- The build writes weak stubs for symbols the runtime still names from upstream.
  CMake runs `recomp/guest_stubs.py` and compiles the output.

The upstream built-in mods and cheats are removed.

## Game files

User files live under `game/`.
Drop a `.wux` into `game/` and put keys in `game/keys.txt` (Cemu format: `common=` plus title-id lines).
`nsmbu game` renames the image to `New Super Mario Bros. U (USA).wux` or `(Europe).wux`, extracts into a version folder, and can recomp.
Recommended ids are `usa-base`, `usa-1.3.0`, `eu-base`, `eu-1.3.0`, `nsmbu-nslu-usa`, and `nsmbu-nslu-eu`.
Keep the base disc and the 1.3.0 merge in separate folders (`*-base` vs `*-1.3.0`).
A version folder only needs `code/`, `content/`, and `meta/` to play.
Disc images and `keys.txt` stay at the `game/` root.
See [game/README.md](../../game/README.md) for the layout.
`nsmbu game usa-1.3.0` activates that folder; add `--recomp` to recomp without the menu.
It writes `game/active`.
Build, launch, and playtests resolve the active folder with `game_versions.active_dir()` (for example `game/usa-1.3.0/`).
`nsmbu extract` still extracts the active dump alone if you need that step by itself.

Inside a version folder:

- `update/` — optional matching 1.3.0 update (USA title version 64, or Europe 80), with `code/`, `content/`, `meta/`.
  Without it, a known USA or Europe base-disc RPX (title version 0) is allowed.
- `code/`, `content/`, `meta/` — extract output (base disc, or base plus update for `*-1.3.0`)

Keys: `game/keys.txt`, or `WIIU_COMMON_KEY` for the common key only.

`.gitignore` ignores all of `game/` except `game/README.md`.

Extract (from `nsmbu game` or `nsmbu extract`) checks `update/` under the active dump when present.
It extracts the matching root `.wux` into `code/`, `content/`, and `meta/`.
It applies `update/` over those folders when present, then checks that `code/red-pro2.rpx` is a known build.
See [builds.md](builds.md) for the address map between those builds.

`nsmbu build` configures `build/` in **Debug** and builds `nsmbu`.

If the active dump has `code/red-pro2.rpx`, `nsmbu build` runs `recomp.py` into `build/gen` when the RPX is newer than the generated code.
A change to the contents of `hooks.txt` or a `hooks_*.txt` file does the same.
The listed intercepts are in [hooks.md](hooks.md).

Otherwise it runs `stubgen.py` so the tree links without your RPX.

`nsmbu build --release` uses **Release**.

`nsmbu build --sanitizer` adds AddressSanitizer and UBSan.

Clang needs a GNU `libstdc++` (for example `libstdc++-14-dev` on Ubuntu).
`tools/build/build.py` adds the matching `-L` path when it finds `libstdc++.so` under `/usr/lib/gcc/`.

The `nsmbu` CLI exports `NSMBU_USER_DIR` to the gitignored `nsmbu/` folder on dev commands.
`nsmbu launch` starts `build/debug/nsmbu` with `NSMBU_GAME_DIR` and `NSMBU_SAVE_DIR` set from the active dump and `nsmbu/save`.
Default debug env vars (`NSMBU_PROFILE`, `NSMBU_VK_STATS`, `NSMBU_SYNC_STATS`) are set when they are not already in the environment.
`just run` passes `--no-debug-env` and does not set them.
`NSMBU_CRASH_RECOVERY` is not one of them.

`nsmbu launch --no-debug` skips those debug defaults.
It still uses `nsmbu/`.

Portable installer releases keep their own `data/nsmbu` (settings and `save/`) via `portable.txt`.
The setup importer can also read `<repo>/nsmbu` from a source checkout.

`nsmbu launch --trace` passes `--trace` for HLE logging.

`nsmbu launch --gdb` and `nsmbu launch --lldb` run the game under a debugger.

`nsmbu run` runs `nsmbu build` then `nsmbu launch`.

`nsmbu run --release` runs `nsmbu build --release` then `nsmbu launch --no-debug`.
This is the configuration the released installs use.

`nsmbu run 3` loads save slot 3 after boot.
The number is the save slot.
Slots are 1 through 5.
The load starts at TV frame 200 and waits until the boot threads exist.

`nsmbu run 1-1` does not load a save state.
It passes `--open 1-1` to the native boot skip.
The native skip applies the chosen save file (default 1; `--save 2`) and enters the pack.
Any `N-M` token with that shape works the same way.
A `course_res_pack` file works the same way.
`nsmbu open game/content/Common/course_res_pack/1-27.szs` starts course `1-27`.
The loading card needs the pending course, not the save's current course.
That state is in [Opening a course](#opening-a-course).
You cannot pass a slot and a course pack on one launch.

`nsmbu profile` runs `build/debug/nsmbu` with the fixed-scene profile env (`NSMBU_NO_AUDIO`, profile and Vulkan stats, slow-swap log) and prints the log path.
Default load is slot 2 at TV frame 700; the run stops at TV frame 1100.
Pass a slot number, or `--exit-at`, `--load-at`, or `--log`.
Use a Release binary (`nsmbu build --release`) for hitch checks.

`nsmbu recomp` runs `recomp.py` only.

Build and launch are in [commands.md](commands.md).

Put an extracted game you own under `game/<id>/` and run `nsmbu game` to activate it.

Tools then use that folder’s `code/`, `content/`, and `meta/` directly.

The headers match the USA v1.3.0 executable (title `0005000010101d00`, title version 64).

A disc image without that update has a different `red-pro2.rpx`.

Addresses in `decomp/include` will not match that older file.

`game/` and `*.rpx` are gitignored.

## Recompile

Use Clang.

The generated C uses `musttail`.

```bash
python3 recomp/recomp.py game/usa-1.3.0/code/red-pro2.rpx build/gen
cmake -S . -B build -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
cmake --build build
```

The NSMBU executable does not call the guest stub symbols.

A generated game function with the same name replaces the stub.

The first run will miss Cafe OS imports the upstream title never called.

Add those imports in `runtime/src/hle/` after the recompiler report lists them.

## Opening a course

`nsmbu open 1-5` and `nsmbu open game/content/Common/course_res_pack/1-5.szs` enter the same course.
The file name and the course id are the pack name `1-5`.
A bare `1-5.szs` is read from `game/content/Common/course_res_pack/`.

The command passes the pack to the native boot skip.
The native skip applies save file 1, then runs the same story transition as `Scene.load_pack`.
`load_pack("1-5")` is `load_story(0, 4)`.

## Pack name

The pack string is `world-course` with the numbers players see.
World is 1 through 9.
The course number in the name is 1 through 256.
English titles and map node ids for each pack are in [game/world/levels.md](../game/world/levels.md).

`CourseInfo` stores both numbers minus one.

| Pack | World byte | Course byte | File |
| --- | --- | --- | --- |
| `1-1` | 0 | 0 | `course_res_pack/1-1.szs` |
| `1-5` | 0 | 4 | `course_res_pack/1-5.szs` |

World byte 0 is Acorn Plains, the first world.
Course byte 0 is level 1 of that world.
A loading card that still has those two bytes says level 1 of Acorn Plains.

The file name is `sprintf("%d-%d", world_byte + 1, course_byte + 1)`.
That string is the `%s` in `course_res_pack/%s.szs` (`f_029D3150`).
`course_no` is the pack course minus one.
It is not a separate map-node index.

## CourseInfo

`CourseInfo::sInstance` is `0x101D18EC`.
The object is 0x24 bytes.
`mCourseNow` starts at `+0x10`.
`mCourseNext` starts at `+0x1C`.

| Field | Offset | Role |
| --- | --- | --- |
| Now world | `+0x10` | World of the course that is already current |
| Now course | `+0x11` | Course of the course that is already current |
| Now file | `+0x12` | Save file index |
| Now goto | `+0x13` | Next entrance inside the course. `0xFF` means unset |
| Next world | `+0x1C` | World of the course being entered |
| Next course | `+0x1D` | Course of the course being entered |
| Next file | `+0x1E` | Save file to use for that entry |
| Next goto | `+0x1F` | Entrance for that entry. `0xFF` means unset |

The constructor writes 0 to the world and course bytes, both now and next.
A new file therefore starts as pack `1-1`.

`CourseInfo::setNextWorldNo` (`0x024D293C`) writes `+0x1C` only when `+0x1C` already equals `+0x10`.
`CourseInfo::setNextCourseNo` (`0x024D2954`) writes `+0x1D` only when `+0x1D` already equals `+0x11`.
If next and now already differ, the setter returns and the pack does not change.

`Scene.load_pack` copies now into next before `Scene::setCourse_Story` (`0x029941D0`).
The setters then accept the requested world and course.
`setCourse_Story` requests `CourseTask` `0x0202B4C8`.

Course setup `f_024BD86C` calls `f_024D29A4`.
That function copies `+0x1C` into `+0x10` and `+0x1D` into `+0x11`.
The pack file is chosen from the now bytes after that copy.

## Loading card

The card is drawn before that copy.
Until the copy, now is still the save's course.
On a new file that is world 0, course 0, so the card says level 1 of Acorn Plains even while next already holds `1-5`.

The banner reader uses next when next is a real course and differs from now.
After the copy, next and now match, so the same reader keeps the course you entered.

Two pieces of the card use that pair.

### Green digits

The green number is not MSBT text.
Course setup writes three picture-pane glyph bytes.
`0xFF` is a blank slot.
A digit from 1 to 5 maps to picture frame `digit - 1`.
Level 5 uses frame 4.
A digit above 5 has no frame in this map, so that glyph stays blank.
The bytes live on the course-task entry and on the copied `FieldGameData`.
Entering from the world map fills them on the save path (`f_024BADF4`).
A direct `load_pack` skips that fill.
The port does not refill those bytes.
A direct open can leave the green number blank.

### WorldCourse text

The words "Acorn Plains" and the level number in the sentence are an MSBT `WorldCourse` message.
The message tags read `MainGame` (`0x101E7D7C`) at `+0x19C` (world) and `+0x1A8` (course).
`f_0267CB3C` prints `course + 1`.
Course byte 0 prints 1.
World byte 0 selects Acorn Plains.
A direct open writes that world and course into `MainGame+0x19C` and `MainGame+0x1A8` before the card expands.
The card names the opened course.

## State a direct open needs

1. Next world and next course equal the pack (`0` and `4` for `1-5`), and they equal now at the moment `setNext*` runs so the write is accepted.
2. The loading card reads next while it still differs from now.
3. `MainGame+0x19C` and `MainGame+0x1A8` hold that same pair before the `WorldCourse` text expands.
4. The three glyph bytes hold the 1-based digits of `course + 1`.
5. After `f_024D29A4`, now matches next, and `course_res_pack/1-5.szs` is the file that loads.
6. On return to the world map, map checkpoint and pose must match that pack.
   Direct open skips the map enter path that calls `FieldGameData::setCheckPoint` (`0x024BADF4`).
   Without a resolvable pose, `CourseSelectPlayer` never appears on the node.
   The runtime seeds checkpoint and `MainGame+0x19C/+0x1A0/+0x1A4` from `CourseInfo` world/course when the checkpoint is still missing.
   Checkpoint `index` is the path node index (`W101` is 1).
   Course slot (`node+0x58`, 0 for `W101`) is a different field.
   Hooks run on course-out and CourseSelectPlayer setup.
   Resolution walks `CourseSelectMgr` paths for a node named like `W101` (pack `1-1`).
   Do not match on path node `+0x50/+0x54` alone; those fields are often `0,0` for many nodes (including the world start).
   Do not use the save file `worldMapLocation` alone; the template save is not the opened course.
   Live `CourseSelectPlayer+0x110` is an object pointer (used after `NMSndObject::calc`), not world position.
   Only write node floats into `+0x110/+0x114/+0x118` during createLater packing.
   After spawn write `+0x50/+0x54/+0x58` only.
   The title follows the opened course.
   The drawn world-map view does not.
   `CourseSelectCamera` at profile 857 stays at the origin, and that position is not the shot.
   `f_021E0288` selects a camera rail with `MainGame+0x1AC` world, `+0x1B0` section, and `+0x1B4` rail index.
   `getPath` at `CourseSelectMgr+0x18` returns that rail list.
   Each rail is `0x448` bytes and starts at path `+0x28`.
   Save apply leaves those three at `-1`.
   The runtime writes the opened node into the player pose.
   It writes the rail named for that node (`W101` for pack `1-1`) into `+0x1B4`.
   Hook `0x021E0288` does that write once, before the original path select, after the map manager exists.
   The runtime also writes the save slot `worldMapLocation` (world byte is 1-based) and checkpoint byte `+0x43` to that node index.

## Save confirm and `--open`

A keyboard confirm and `--open W-C` both reach `SaveMgr::applySaveFile` (`0x029D7648`).
The two paths leave different state.
The keyboard confirm stops on the world map for the record that you chose.
`--open` skips that map and starts `CourseTask` for the pack.

Addresses are USA v1.3.0.
The save layout is in [intro-skip.md](../modding/intro-skip.md).
The course enter and the map return are in [Opening a course](#opening-a-course).
The bodies are in `decomp`.

## Keyboard confirm

The boot GamePad popup is factory `0x0298AD3C`.
The title is `TitleScene` (`0x0202B51C`).
One A on the title opens `MenuScene` (`0x0202B61C`).
A story confirm runs `MenuScene::confirmFile` (`0x0297EC3C`).

`confirmFile` returns when `MenuScene + 0xDB1` is 0.
When `MenuScene + 0xDB2` is set, the call is the story branch.
That branch reads the file number at `SubjectMgr + 0x1E7E`.
It calls `sub_024CE594`, then `sub_0297EAAC`.
It sets `CourseInfo` enter type to 1.
It then calls `Scene::setNextScene` for `CourseTask` (`0x0202B4C8`) with fader 0.
When `+0xDB2` is clear, the call is the challenge branch.
That branch calls `sub_024CD904` and `setNextScene` for factory `0x024C11F4`.
Both branches set `MenuScene + 0x1CAD` to 1 and change to the state id at `0x1022C1D0`.

`confirmFile` has no call to `SaveMgr::setLastFile`, `applySaveFile`, or `writeBackAppliedSave`.
`sub_0297EAAC` is still without a body.
`setLastFile` (`0x029D714C`) only stores the file index in `header.last_file`.

## Apply and write-back

`SaveMgr::applySaveFile(u8 file)` picks the record, then calls `CourseInfo::reset` (`0x024D2904`).
`reset` clears the now course and the next course to the constructor values.
The backup record is `file * 0x204 + 0xC28` when the flag byte there is set.
Otherwise the record is the main copy at `0x10 + file * 0x204`.

An empty record (`+0x00` is 0) copies a default `FieldGameData`.
When the apply-gate byte at `0x101E7D9C + 0x11` is set, the empty path calls `sub_029D7200`.
It then sets the mode to `FieldGameMode::cBoostRush` and calls `FieldGameData::sub_024C2230`.
It finishes with `sub_029CF2D0`.

An existing record calls `sub_029D727C`, then copies a default `FieldGameData` and sets the mode from record `+0x01`.
It calls `sub_024C2230` with that mode.
A set apply-gate calls `sub_029D7200`.
A clear apply-gate writes the character table at `0x10170BA8` into each player at `+0x0C`.
`sub_024C1FC4` takes record bytes `+0x10` through `+0x13`.
Lives, mode bits, and the extra byte come from `+0x0C`, `+0x14`, and `+0x18`.
Record `+0x4E` is stored at `FieldGameData + 0x164`.
Record `+0x02` is the coin count, stored through `sub_024C203C`.
Play seconds come from record `+0x30`, capped at `999999999`, and land at `FieldGameData + 0x138`.
`sub_029CF590` then takes the record.

`SaveMgr::writeBackAppliedSave` (`0x029D7CC8`) builds another default `FieldGameData` over the live data.
It sets the mode to `FieldGameMode::cChallenge`.
It calls `CourseInfo::reset`.
It calls `sub_029CFB54` with the three main records at `0x10`, `0x214`, and `0x418`.

## Save continue

`sub_029872BC` takes the source task.
It reads `header.last_file` and the exists byte at `last_file * 0x204 + 0x10`.
An existing record calls `MainGame::setNewGame(false)` and `Scene::setNextScene` for `CourseSelectTask` (`0x0202B86C`) with fader 2.
An empty record calls `setNewGame(true)`, clears the `u16` at `MainGame + 0x21E0A`, and requests factory `0x0202B570` with fader 2.
For each entered player whose character is `cPlayerCharacter_NumCore`, it sets `player_mode` to `cPlayerMode_Normal`.
It writes `0x00020002` to `Scene + 0x6C` and writes 0 to `FieldGameData + 0x15C`.
It copies the play-log byte at `*(0x101D4D70) + 0xA1772` into `MainGame + 0x14`.
USA and Europe base discs use `0xA09C2` for that byte.
It then calls `sub_029D9E80`.

## Map entry

`FieldGameData::sub_024C2230` takes a `FieldGameMode` and ignores that argument.
It reads `mGameMode` from the object.
It clears the coin count and each player coin count.
Coin battle and coin edit clear the checkpoint and blank the three banner bytes at `+0x13D`.
They set next file 0, next goto `0xFF`, and enter type 1.
Challenge only clears the checkpoint and blanks those banner bytes.
Any other mode keeps the checkpoint when its index is not `-1` and `sub_024BADCC` matches the `CourseInfo` next world and next course.
That match copies checkpoint bytes `+0x10` through `+0x12` into the banner bytes and sets enter type 2.
The next file and next goto come from checkpoint bytes `+0x06` and `+0x07`.
A failed match clears the checkpoint and uses enter type 1.
The function then writes `0xE` across `+0x144` and sets `+0x1A4` to 0 and `+0x164` to `0xE`.

`FieldGameData::setCheckPoint` (`0x024BADF4`) stores the map node.
The index goes at `+0x00`.
World, course, file, and goto go at `+0x04` through `+0x07`.
Three banner bytes go at `+0x10`.
A later quit on the keyboard path returns to that checkpoint.

## `--open`

`--open W-C` stores the pack in `mods::packages::open_pack`.
`native_intro_skip_tick` presses A on the boot popup.
It presses A for three steps, every 30 steps, up to four times.
If the popup remains, the skip forces `TitleScene`.
The skip does not open `MenuScene`.
The skip does not call `confirmFile`.

The default skip still calls `apply_save_file(0, world, course, true)`.
File index 0 is save file 1.
`--save F` passes file index F-1.
The keyboard confirm can select file 1, file 2, or file 3.
`apply_save_file` writes `header.last_file`.
It writes the pack into `CourseInfo` next world and next course.
It clears the apply-gate byte at `0x101E7D9C + 0x11`.
It then calls `SaveMgr::applySaveFile`.

`applySaveFile` calls `CourseInfo::reset`, so the pack bytes written just before that call are gone.
The skip does not call `writeBackAppliedSave`.
The skip does not call `sub_029872BC`.
After `applySaveFile`, the host copies the new-game flag from that function.
An existing record (byte `0x10` of `savedata + file * 0x204`) stores 0 at `MainGame + 0x1C`.
An empty record stores 1 there and clears the `u16` at `MainGame + 0x21E0A`.
The host stores 0 at `FieldGameData + 0x15C`.
A player slot whose entered byte is set and whose character word at `+0x0C` is 4 gets mode 1 at `+0x08`.
`Scene + 0x6C` stays unchanged.
The host then writes `MainGame + 0x14` and the play-log byte as **1 Player / GamePad**.
Directed open skips `GameSetupScene`, which normally creates the play log at `*(0x101D4D70)`.
If that pointer is still 0, the host calls `0x025756D8` with a heap that can hold the play log and then writes the byte.
Create reads the heap from `r3`.
The current heap at directed open can be too small for that object, so the host walks parent heaps until an alloc of that size succeeds.
`sub_029872BC` would replace that byte from the play log.
`sync_directed_controller` clears it when the GamePad screen is off and a directed pack is active.

`scene_load_story_transition` copies `CourseInfo` now into next.
It calls `Scene::setCourse_Story` (`0x029941D0`) for the pack.
`setCourse_Story` writes the next world and the next course, then calls `setNextScene` for `CourseTask`.
`setNextScene` (`0x02994164`) queues the scene when `sub_0299477C` returns true, then calls `sub_02029B9C`.
Before that call, `nsmbu_arm_story_checkpoint` writes a checkpoint.
It leaves index 0 or 1 in place when that slot already matches this course.
Otherwise the index is `-1`.
Goto is `0xFF`.
The file byte is `header.last_file`.
After that queue succeeds, `sub_024BADCC` compares the checkpoint with the pack.
A result of `-1` sets next file 0, next goto `0xFF`, and enter type 1.
Any other result copies checkpoint `+0x06` and `+0x07` into the next file and the next goto, and sets enter type 2.
`nsmbu_directed_open` stores the pack and sets `g_have_pack`.
It writes `MainGame + 0x19C` and `MainGame + 0x1A8`.
The course that loads is the pack.

## What still comes from the file

`applySaveFile` copies an existing record into `FieldGameData`.
Coins, lives, play seconds, and the player table load.
A clear apply-gate selects the table at `0x10170BA8`.

These keyboard steps do not run for `--open`:

- `writeBackAppliedSave` does not call `sub_029CFB54` for the three records.
- `sub_029872BC` does not request `CourseSelectTask` for an existing file.
- `sub_029872BC` does not request `0x0202B570` for an empty file.
- `sub_029872BC` does not write `Scene + 0x6C`.
- The host does store the new-game flag from the exists byte, and it does store 0 at `FieldGameData + 0x15C`.
- The host writes the checkpoint before `setCourse_Story`.
  The index stays `-1` unless slot 0 or 1 already matches this course.
- `MainGame + 0x1AC`, `+0x1B0`, and `+0x1B4` stay at `-1` until the map camera hook runs.
  That hook writes the opened course's rail index into `+0x1B4`.

## Exit from the course

A keyboard quit uses the checkpoint from `setCheckPoint`.
`--open` writes index `-1` before the course, unless slot 0 or 1 already matches.

`hook_02994164` clears `g_directed_pose` and `g_left_course` when the next scene is `CourseTask`.
That clear runs as `--open` enters the course.
`g_have_pack` stays set.

`AreaTask::setCourseOut` (`0x024B814C`) stores 1 at `AreaTask + 0x74D`.
The port site on that address seeds the map only when `g_have_pack` is set.
A keyboard boot leaves `g_have_pack` clear, so that site does not seed.
Course-out site `0x024B8324` calls `nsmbu_mark_course_left`.
That sets `g_left_course`.
The same site then calls `seed_map_return_pose`.

With `g_have_pack` set, the seed takes the world and course from the pack.
It looks up the map node by name (`W201` for pack `2-1`).
It writes that node into `MainGame + 0x19C`, `+0x1A0`, and `+0x1A4`.
`write_map_camera_pose` writes the same node into `MainGame + 0x1AC`, `+0x1B0`, and `+0x1B4`.
The seed then replaces `+0x1B4` with the rail index of the opened node name when that rail exists.
Pack `1-1` uses the name `W101`.
Pack `2-1` uses `W201`.
`+0x1B4` is a rail index.
The stride is `0x448` at path `+0x28`.
The player node index stays in `+0x1A4`.
Hook `0x021E0288` runs the seed once before the original camera select.
Later map frames do not write that rail again.

The player stands on the pack node.
The quit shot uses that same node's rail.
The FieldGame checkpoint index stays `-1` on that quit unless the course collected a midway flag in slot 0 or 1.
`0x0259A6B4` reads that index.
An index of 0 or higher draws the red midway mark beside the coins.
`CourseSelectCamera` at profile 857 stays at the origin.
That origin is not the shot.

The seed also writes the in-memory save slot.
Slot `+0x04` receives the pack world plus one.
Slot `+0x05` receives the section.
Slot `+0x06` and checkpoint byte `+0x43` receive the node index.
A later write of `rp_savedata.dat` stores that node in place of the location from boot.
The keyboard path leaves the slot location until the player moves on the map and the game saves.
The pause-menu quit and the checks that did not run are in [Native boot skip](../modding/intro-skip.md#map-return-after-directed-open).

## Course data files

All addresses are USA v1.3.0 `red-pro2.rpx`.

## The two data sources

A course stage draws its data from two layers:

| Layer | What it holds | Where it comes from |
| --- | --- | --- |
| Resource pack | Textures, layout, audio, actor prefabs | `Common/course_res_pack/<pack>.szs` |
| Course data | Blocks: environment, entrances, map actors, areas, rails | see below |

The course data layer is a set of flat blocks.
The struct that points at them is `CourseDataFile` (`decomp/include/map/CourseData.h`, 0x3B8 bytes).
It holds for each block a pointer, a byte size, and an entry count (`mBlock`, `mBlockSize`, `mBlockEntryNum`, 15 entries, `cBlock_Num`).

`CourseData` is a 4-slot array of `CourseDataFile`
(0xEF0 bytes, 4 x 0x3B8) with the eraser/starter static pool at `+0xB0`.

## Normal flow: the pack

`Scene.load_pack` (`f_029D3150`) is given the pack name `world-course` (for example `1-5`).
It opens `Common/course_res_pack/1-5.szs` through the runtime file device.
Replacing that `.szs` on disk loads a modified level.
A content pack on the Mods tab can replace the same guest path.
**New mod** asks for name, author, version, and description, then writes an empty content folder at `mods/<id>/content/Common/course_res_pack/`.
**Edit Mod Metadata** on that mod reopens the dialog and writes those fields back to `manifest.json`.
**Add level** copies a stock pack into that folder as `<pack>.szs`.
See [mod manager](../modding/mod-manager.md).

## Custom course channel: save device `course/course%d.bin`

The game itself has a second channel that loads course data from the
save device, not from the pack:

1. The account save mount (`save_act://`) can keep one record per world-course.
   That record channel is separate from the 8-byte `rp_personal_savedata.dat` blob (see [personal-savedata.md](personal-savedata.md)).
   The manager used for record lookup sits with `ResMgr::sInstance` (`0x101E7D94`).
   The record name is the pack name `world-course` (built by the `%d-%d` site at `0x029CB3B0`, world and course + 1).
2. Inside that record sit four files `course/course1.bin` ..
   `course4.bin`.
   The format string is at `0x100E600C`; the index passed to the sprintf call at `0x02699B30` is slot index + 1.
3. `CourseData::instance()` (`0x0269A1B0`) lazily builds the singleton
   into `0x101EB048` / `0x101EB04C` (ctor `0x0269A144`, static pool
   pre-cleanup at `0x02699394`).
4. `CourseData::loadRecordCourseFiles` (`0x0269A244`) loops the four slots.
   Each slot calls the per-file loader (`0x02699AD4`):
   - format the name,
   - ask the personal savedata manager (`0x029D33EC`, vtbl-based,
     name + out pointer) for the file image,
   - the query returns a data pointer or null,
   - on success the loader stores the slot index into
     `CourseDataFile::mIndex` (first member, `+0`) and then parses the
     image.
5. The parser (`0x0269972C`) reads a table of pairs
   `{ content_offset, content_size }` (8 bytes per block) in front of
   the image and walks it:
   - entry size per block comes from a constant table in the
     `.data2` region at `0x100E5FCC`
     (`128, 24, 28, 8, 28, 20, 24, 24, 4, 28, 12, 24, 24, 12, 20`,
     matching `cBlock_Num` = 15; the first word `0x0269B36C` is a
     code address, so the table starts at `+4` and the actual C code
     indexes that size table with a compare ladder instead of a plain
     loop),
   - when the content byte size divides evenly by the entry size:
     `mBlock[i] = image + content_offset`,
     `mBlockSize[i] = content_size`,
     `mBlockEntryNum[i] = content_size / entry_size`,
     and the read parser skips ahead `content_size` bytes,
   - the non-divisible branch stores the byte size into the block
     pointer slot instead of a pointer (stub entry, as read),
   - slots that stayed empty get the out-of-image pointer (invalid
     marker) at the tail (`0x026998AC`).

Consumers read the slots through `CourseData::getFile(index)`
(`0x0269A2DC`; null-safe pure read that returns the slot whose
`cBlock_AreaData` block pointer at `+0x28` is set).

`CourseDataFile::getMapActor` (`0x02699C08`) only serves the MapActor type `0x1E6` area-hook path in `AreaTask` (`setupMapActorAreaHook_1E6` / `findMapActorAreaHook_1E6ForCurrentArea`).
It is not the level sprite spawn path.
Level MapActor spawn goes through singleton `0x101C30C0` (`ActorCreateMgr`, beside `ActorMgr::sInstance` at `0x101C30C8`):

- Area enter (~`0x024B5D30`): `0x0200684C` or `0x02006F18`.
- AreaTask calc (`0x024B75A8`): per-frame `0x02007A5C` (walks parse-built
  MapActor tables at CourseDataFile `+0xb8` / `+0x1b8`).
- Spawn one from `MapActorData`: `0x02004C84` → `ActorMgr::createImmediately`
  (`0x02009A58`), profile via `MapActor::cProfileID` (`0x101ECD8C`).
- Box / region walk that calls spawn-one: `0x02004EC4`.

`0x024BDEF0` is mid-`CourseTask::prepare` pack/file load, not MapActor spawn.
World-map boot at `0x029CB390` still loads the four course files and registers map actors for every loaded slot against the map.

## What this means for a modified level file

Two working channels, in increasing invasiveness:

1. Pack replacement: ship a new `Common/course_res_pack/<pack>.szs`.
   The runtime file device already routes this.
   No save data involved.
2. The custom course record: put `course1.bin` under the `world-course` record the game asks for, and the game parses it into a `CourseDataFile` slot with the above parser.
   Blocks are plain memory images, no SARC wrapper, which makes this channel attractive for writing game-side edits (the style the coin-edit feature uses).

What is still open for 2:

- Who writes `courseN.bin` into the record (the save device write site,
  sibling of `0x029D33EC`).
- Which pack/flow opens a course using a loaded slot versus the pack.
- The exact producer of the pair table: likely one entry per
  `cBlock_*` (`cBlock_Num` = 15 matches), from the pack side.
- `registerBlocks` non-divisible stub branch reading: confirm against
  a real record when one is available.

## Level runtime

All addresses are USA v1.3.0 `red-pro2.rpx`.

## Task and scene flow

The normal story transition is:

1. `Scene::setCourse_Story` (`0x029941D0`) requests the `CourseTask` factory
   `0x0202B4C8`.
2. `Scene::setNextScene` (`0x02994164`) hands the factory to the task manager.
3. `CourseTask` is created and course setup `f_024BD86C` runs.
4. Course setup calls `ResMgr::loadCourseResPack` at `0x024BDF3C`.
5. Course setup copies the next world and course bytes into the now bytes
   through `f_024D29A4`.
6. `AreaTask` (`sInstance` `0x101D1598`) owns the active area and actors.
7. Leaving the course destroys the course task and its heap.

`Scene.load_pack` leaves the live course and re-enters it.
While that leave is pending, course setup `f_024BD86C` is skipped.
The task manager still runs the next course-enter steps, `f_024BE4FC` and `f_024BFA50`.
Those are skipped too.
`f_024BE4FC` calls `InputMgr::setupCourseControllers_`.
`f_024BFA50` reads `InputMgr` at offset `0x574`.
TitleScene bring-up then does not run those steps against a torn-down `InputMgr`.
The course HUD (`f_0252F900`, `f_0252D9C0` on a base disc, `f_025CF020`) returns when `AreaTask` is null.

`CourseTask::sInstance` is `0x101D15F0`.
`CourseInfo::sInstance` is `0x101D18EC`.
`ResMgr::sInstance` is `0x101E7D94`.

The course task and area task classes are not matching decompilation yet.
Their headers and the generated C are enough to follow the load and teardown boundaries.

## Pack load path

`ResMgr::loadCourseResPack` is `0x029D3150`.
Do not use `0x029D30EC` for this function: that address is `CourseArchiveResHolder::CourseArchiveResHolder`.

The load path is:

1. Build `course_res_pack/<world>-<course>.szs`.
   `RDashMgr::isNSLU` can prepend `rdash://`.
2. `ResMgr::loadCourseResPackImpl_` (`0x029D2A20`) opens the file through the
   sead archive file device.
3. The runtime file HLE opens the host file.
   `runtime/src/hle/fs.cpp` does not cache file contents.
4. The sead SZS decompressor expands the file.
5. The outer file is a SARC.
   Its entries are the inner `<world>-<course>` SARC, actor archives, and tileset archives.
6. `loadCourseResPackImpl_` loads the inner entries into
   `ResMgr::mResHolderTreeMap` by name.
7. `ResMgr::mpCourseArchiveRes` points at the archive used for course files.
8. `new (heap) CourseArchiveResHolder(...)` clears `mpCourseArchiveRes` when
   the course heap is destroyed.

Course setup passes `heap = 0` to `loadCourseResPack`.
That is the current sead heap, normally the course heap.
The outer archive and the inner archive holders are therefore course-scoped.

## Example: `1-21.szs`

`game/content/Common/course_res_pack/1-21.szs` is Yaz0 compressed.
It expands to 30,859,264 bytes.
The outer SARC has 20 entries, including:

- the inner `1-21` SARC,
- actor archives such as `obj_gear`, `obj_dokan`, `kameck`, and `bunbun`,
- tileset archives such as `Pa0_jyotyu`, `Pa1_1-21_1`, and `Pa2_1-21_1`.

The inner `1-21` SARC holds the `course` folder with
`course1.bin` and the `course1_bgdatL*.bin` layer files.

## Cache and lifetime

| State | Owner | Lifetime | What it means for an edit |
| --- | --- | --- | --- |
| Host file contents | host file system | reopened on every guest open | a fresh open sees the new bytes |
| Content replacement map | `mods::content` | startup to exit | paths are fixed; mapped file bytes are not |
| `mpCourseArchiveRes` | `ResMgr` | cleared by `CourseArchiveResHolder` | points at the current course archive |
| `mResHolderTreeMap` | `ResMgr` | holder objects live on their heap | entries already present are skipped |
| `ResourceMgr` resources | current heap | usually the course heap | resources die with the course heap |
| `ChallengeResCacheMgr` | challenge tasks | cache heap | challenge mode can keep a course archive loaded |

The important case is a cached inner archive.
`loadCourseResPackImpl_` skips an entry when `isArchiveResLoaded(entry.name)` is true.
A normal course exit destroys the course heap, which destroys the holders and removes those entries.
If a holder survives on a persistent heap, an edited inner archive or actor archive can stay stale.

`Profile::loadResource` also loads `actor/<name>.szs`.
An actor archive already loaded from the course pack wins because the key is already in `mResHolderTreeMap`.
That is why actor edits inside the pack must refresh the course-scoped entry, not just the `actor/` file.

## Decompilation gaps

The useful next targets are:

- `ActorCreateMgr` MapActor spawn chain (`0x02007A5C`, `0x0200684C` /
  `0x02006F18`, spawn-one `0x02004C84`, box walk `0x02004EC4`).
- `AreaTask` area reset or recreate paths for in-place soft reload.
- Course heap ownership for the archive holders.
- The challenge cache path through `ChallengeResCacheMgr`.
- Whether any persistent heap keeps a `ResHolder` for an actor or tileset.

A matching decompilation only becomes necessary if stale archive entries are observed across a course transition.
The product path for pack re-enter versus in-place soft reload is in [level hot reload](../modding/level-hot-reload.md).
