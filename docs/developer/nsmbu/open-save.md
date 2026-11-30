# Save confirm and `--open`

A keyboard confirm and `--open W-C` both reach `SaveMgr::applySaveFile` (`0x029D7648`).
The two paths leave different state.
The keyboard confirm stops on the world map for the record that you chose.
`--open` skips that map and starts `CourseTask` for the pack.

Addresses are USA v1.3.0.
The save layout is in [intro-skip.md](../../modding/intro-skip.md).
The course enter and the map return are in [course-open.md](course-open.md).
The bodies are in `vendor/decomp`.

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

The skip calls `apply_save_file(0, world, course, true)`.
File index 0 is save file 1.
The keyboard confirm can select file 1, file 2, or file 3.
`apply_save_file` writes `header.last_file`.
It writes the pack into `CourseInfo` next world and next course.
It clears the apply-gate byte at `0x101E7D9C + 0x11`.
It then calls `SaveMgr::applySaveFile`.

`applySaveFile` calls `CourseInfo::reset`, so the pack bytes written just before that call are gone.
The skip does not call `writeBackAppliedSave`.
The skip does not call `sub_029872BC`.
`setNewGame` does not run, and `Scene + 0x6C` stays unchanged.
`FieldGameData + 0x15C` stays at the mode `applySaveFile` wrote.
The host then writes `MainGame + 0x14` from the Pro Controller setting.
`sub_029872BC` would replace that byte from the play log.
`sync_directed_controller` clears it when the GamePad screen is off and a directed pack is active.

`scene_load_story_transition` copies `CourseInfo` now into next.
It calls `Scene::setCourse_Story` (`0x029941D0`) for the pack.
`setCourse_Story` writes the next world and the next course, then calls `setNextScene` for `CourseTask`.
`setNextScene` (`0x02994164`) queues the scene when `sub_0299477C` returns true, then calls `sub_02029B9C`.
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
- `sub_029872BC` does not call `setNewGame(false)` for an existing file.
- `sub_029872BC` does not request `0x0202B570` for an empty file.
- `sub_029872BC` does not write `Scene + 0x6C` or clear `FieldGameData + 0x15C`.
- `setCheckPoint` does not run before the course, because the map enter never runs.
- `MainGame + 0x1AC`, `+0x1B0`, and `+0x1B4` stay at `-1` after the apply.
  `CourseSelectMap::sub_021E0288` (`0x021E0288`) reads those three fields.
  It gets the path from `CourseSelectMgr::getPath` and walks that path to place the map camera.

## Exit from the course

A keyboard quit uses the checkpoint from `setCheckPoint`.
`--open` never called `setCheckPoint`, so the checkpoint index stays `-1` until the runtime seeds it.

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
The seed then replaces `+0x1B4` with the rail index of the name `W201` when that rail exists in the section.
`W201` is pack `2-1`.
A quit from another pack still stores that rail in the camera node field.

The player is placed on the pack node.
The quit shot still frames the world entrance.
For world 2 that entrance is `W2M0`.
`CourseSelectCamera` at profile 857 stays at the origin.
That origin is not the shot.

The seed also writes the in-memory save slot.
Slot `+0x04` receives the pack world plus one.
Slot `+0x05` receives the section.
Slot `+0x06` and checkpoint byte `+0x43` receive the node index.
A later write of `rp_savedata.dat` stores that node in place of the location from boot.
The keyboard path leaves the slot location until the player moves on the map and the game saves.
