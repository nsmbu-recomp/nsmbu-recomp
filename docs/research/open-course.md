# Remaining work for `--open`

`--open` on `main` at `f3cf6c65` loads save file 1 and returns you to that course on the world map.
One USA 1.3.0 boot of pack `1-2` showed a p-squirrel and 99 lives.
The quit landed on map node `W102`.
The items below are open.
The shipped path is in [the `--open` section](../developer/course.md#--open) and [Exit from the course](../developer/course.md#exit-from-the-course).

## The course starts at goto 0

`--open` writes the checkpoint before the world map loads.
`nsmbu_arm_story_checkpoint` stores index 0 and goto 0.
`setCourse_Story` (`0x029941D0`) then selects enter type 2.
The course starts at the start entrance.

A map click calls `FieldGameData::setCheckPoint` (`0x024BADF4`) first.
That call stores the node index and the node goto.
The host can read that goto after `CourseSelectMgr` (`0x101CBE14`) exists.
After you leave the course, the map seed replaces index 0 with the node index.
The entrance from the checkpoint stays goto 0.

## The map player sat left of the node

On the `1-2` quit, the node name was `W102`.
World was 0 and the node index was 2.
The player y matched the node y at `57.528076171875`.
The player x was `-5440`.
The node x was `-4960`.
The gap is 480 units.

The check did not move the player on the map.
A later boot must show if the player stands on the wrong node.

## The quit writes the save location

`seed_map_return_pose` writes the opened node into the live save slot.
Slot `+0x04` receives the pack world plus one.
Slot `+0x05` receives the section.
Slot `+0x06` and checkpoint byte `+0x43` receive the node index.
The next write of `rp_savedata.dat` stores that node.
A keyboard quit keeps the old map location until you move on the map and the game saves.

## The flag always uses save file 1

`native_intro_skip_tick_impl` calls `apply_save_file(0, world, course, true)`.
Index 0 is save file 1.
The flag has no file argument.
A keyboard confirm can select file 1, file 2, or file 3.

## A course index above 40 skips the camera seed

`course_pair_ok` accepts a course index through 40.
`seed_map_return_pose` returns before the rail write when that check fails.
`nsmbu_arm_story_checkpoint` does not use that check.
A higher pack can still enter the course.
The camera seed then does nothing.

## A savestate writes a node index into the rail field

The quit seed writes the camera rail of the node name into `MainGame+0x1B4`.
`nsmbu_apply_map_pose` writes the caller node into that same field.
A savestate restore uses the second write.
Pack `1-1` uses rail name `W101`.
Pack `2-1` uses rail name `W201`.

## Checks that did not run

The live check used one existing save and course `1-2` on USA 1.3.0.
An empty record was not booted.
An empty record stores 1 at `MainGame+0x1C` and clears the `u16` at `MainGame+0x21E0A`.
The loading card was not photographed.

These supported versions were not booted:

- USA base disc
- Europe 1.3.0
- Europe base disc
- USA combo pack
- Europe combo pack

Dumps for those versions are on this machine.
Hook `0x021E0288` is the USA 1.3.0 address.
`recomp.py` maps that address for the other builds.
