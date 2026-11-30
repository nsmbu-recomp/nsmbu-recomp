# Save confirm and `--open`

A keyboard confirm and `--open W-C` both call `applySaveFile` (`0x029D7648`).
The two paths do not leave the same state.
The keyboard confirm stops on the world map for the record that you chose.
`--open` skips that map and starts `CourseTask` for the pack.

Addresses are USA v1.3.0.
The save layout is in [intro-skip.md](../../modding/intro-skip.md).
The course enter and the map return are in [course-open.md](course-open.md).

## Keyboard confirm

The boot GamePad popup is factory `0x0298AD3C`.
The title is `TitleScene` (`0x0202B51C`).
One A on the title opens `MenuScene` (`0x0202B61C`).
A story confirm runs `MenuScene::confirmFile` (`0x0297EC3C`).

That confirm pairs `SaveMgr::setLastFile` (`0x029D714C`) with `applySaveFile`.
It then calls `0x029D7CC8`.
`0x029D7CC8` writes the applied game data back into the save records.
Save continue (`0x029872BC`) reads `header.last_file`.
An existing record requests `CourseSelectTask` (`0x0202B86C`).
The same call sets `mIsNewGame` to 0.
An empty record requests the empty-file wrapper `0x0202B570`.
The same call sets `mIsNewGame` to 1.

`applySaveFile` copies the record into `FieldGameData`.
Record `+0x01` is `FieldGameMode`.
Map-entry setup (`0x024C2230`) uses that mode.
Coins, lives, and the player table come from the same record.
The map pose comes from that record.
The player then walks to a node and enters the course.
`FieldGameData::setCheckPoint` (`0x024BADF4`) stores that node.
A later quit returns to that checkpoint.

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
It then calls `applySaveFile`.

`applySaveFile` resets `CourseInfo` (`0x024D2904`).
The pack bytes written just before that call are gone.
The skip does not call `0x029D7CC8`.
The skip does not call save continue `0x029872BC`.
`mIsNewGame` stays at the value the apply left.
`Scene + 0x6C` and `FieldGameData + 0x14C` stay at the values the apply left.
The host then writes `MainGame + 0x14` from the Pro Controller setting.
A keyboard map leaves that byte clear.
`sync_directed_controller` clears it when the GamePad screen is off and a directed pack is active.

`scene_load_story_transition` copies `CourseInfo` now into next.
It calls `Scene::setCourse_Story` (`0x029941D0`) for the pack.
That requests `CourseTask` (`0x0202B4C8`).
`nsmbu_directed_open` stores the pack and sets `g_have_pack`.
It writes `MainGame + 0x19C` and `MainGame + 0x1A8`.
The course that loads is the pack.
It is not the map node stored in the record.

## What still comes from the file

`applySaveFile` does copy an existing record into `FieldGameData`.
Coins, lives, play seconds, and the player table do load.
A clear apply-gate selects the table that writes character ids `0` through `4`.

These steps in the keyboard confirm do not run for `--open`:

- `0x029D7CC8` does not write the applied data back into the records.
- Save continue does not request `CourseSelectTask` for an existing file.
- Save continue does not set `mIsNewGame` to 0 for an existing file.
- Save continue does not request `0x0202B570` for an empty file.
- `setCheckPoint` does not run before the course, because the map enter never runs.
- `MainGame + 0x1AC`, `+0x1B0`, and `+0x1B4` stay at `-1` after the apply.
  `f_021E0288` uses those three fields to choose the map camera path.

## Exit from the course

A keyboard quit uses the checkpoint from `setCheckPoint`.
`--open` never called `setCheckPoint`, so `mCheckPoint.index` stays `-1` until the runtime seeds it.

`hook_02994164` clears `g_directed_pose` and `g_left_course` when the next scene is `CourseTask`.
That clear runs as `--open` enters the course.
`g_have_pack` stays set.

Course-out site `0x024B8324` calls `nsmbu_mark_course_left`.
That sets `g_left_course`.
The same site then calls `seed_map_return_pose`.
The seed runs for this quit because `g_left_course` is set.
`site_024B814C` seeds only when `g_have_pack` is set.
A keyboard boot leaves `g_have_pack` clear, so that site does not seed.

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
