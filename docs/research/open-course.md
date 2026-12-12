# Remaining work for `--open`

`--open` on `main` at `f3cf6c65` loads save file 1 and returns you to that course on the world map.
`:2` or `:3` selects another file.
One USA 1.3.0 boot of pack `1-2` showed a p-squirrel and 99 lives.
The quit landed on map node `W102`.
The five host changes are in the host code.
The game was not booted after those edits.
The 480-unit gap and the save-location write stay as notes.
The shipped path is in [the `--open` section](../developer/course.md#--open) and [Exit from the course](../developer/course.md#exit-from-the-course).

## The host stores goto 0xFF

`--open` writes the checkpoint before the world map loads.
The host stores `0xFF` at checkpoint byte `+0x07`.
`nsmbu_arm_story_checkpoint` stores index 0 and that goto.
`setCourse_Story` (`0x029941D0`) copies that byte into the next goto when the checkpoint world and course match.
That call selects enter type 2.
`CourseInfo::applyNextFileGotoFromCourseData` (`0x024D29B8`) picks the entrance.

On the scripting save, a USA 1.3.0 boot of `1-2` keeps checkpoint index 0 while the course task is live.
The scene creator stays `0x020292B8` for that time.
Status names that creator Map.
`CourseSelect` is null until the quit.
The map seed then stores index 2, the `W102` node.

A map click calls `FieldGameData::setCheckPoint` (`0x024BADF4`) first.
That call stores the node index and the node goto.
The host can read that goto after `CourseSelectMgr` (`0x101CBE14`) exists.
After you leave the course, the map seed replaces index 0 with the node index.
The host stores goto `0xFF` in that checkpoint.

`CourseInfo::applyNextFileGotoFromCourseData` (`0x024D29B8`) picks a goto when the next goto byte is `0xFF`.
The course-data head byte `+0x10` is that goto.
When the word at `CourseTask+0x280` is 1 or 2, and head byte `+0x13` is not 0, `+0x13` replaces `+0x10`.
`CourseDataFile::getNextGoto` (`0x02699BD8`) returns the entry for the chosen byte.

## The map player sat left of the node

On the `1-2` quit, the node name was `W102`.
World was 0 and the node index was 2.
The player y matched the node y at `57.528076171875`.
The player x was `-5440`.
The node x was `-4960`.
The gap is 480 units.

A second boot, from the scripting save, landed on the same point.
The node was `W102` at `(-4960, 57.528076171875)`.
The player was at `(-5440, 57.528076171875)`.
Node `+0x50` reads as 0.
The picture on that first frame is black.
A later frame shows Mario on a yellow node in Acorn Plains, with 99 lives.

Function `0x02267B70` stores 1 at `CourseSelectTask+0xDC9` when `+0xDCA` is 1.
That store is `0x02267C44`.
The function clears `+0xDCA` and changes to state `0x101FD3C8`.
Function `0x02267C70` stores 0 at `+0xDC9` when `+0xDCA` is 1.
That store is `0x02267D48`.
The function clears `+0xDCA` and changes to state `0x101FD3A4`.
A keyboard quit runs `0x02267C70` while `+0xDCA` is 1, so the stick moves Mario.
An `--open` quit left `+0xDC9` at 1 because `+0xDCA` was already 0 in state `0x101FD3C8`.
The active state word is `CourseSelectTask+0xE4`.
After the map exists, the host stores 1 at `+0xDCA` once for that state.
The next calc of `0x02267C70` stores 0 at `+0xDC9`.

## The quit writes the save location

`seed_map_return_pose` writes the opened node into the live save slot.
Slot `+0x04` receives the pack world plus one.
Slot `+0x05` receives the section.
Slot `+0x06` and checkpoint byte `+0x43` receive the node index.
The next write of `rp_savedata.dat` stores that node.
A keyboard quit keeps the old map location until you move on the map and the game saves.

## The flag selects a save file

The default is still save file 1.
That file is index 0.
`:2` and `:3` select the other files.
`open_pack` stays the bare pack.
A keyboard confirm can select file 1, file 2, or file 3.

## A course byte other than 0xFF keeps the camera seed

`course_pair_ok` returns true when the world is 0 through 8 and the course byte is not `0xFF`.
`seed_map_return_pose` writes the camera rail when that check passes.
`nsmbu_directed_open` arms the pack for the same bytes.
`read_course_info` keeps a course byte other than `0xFF`.
It uses the now-course when that byte is `0xFF`.
`nsmbu_arm_story_checkpoint` does not use this check.

## A savestate writes the course rail into the rail field

The quit seed writes the camera rail of the node name into `MainGame+0x1B4`.
`nsmbu_apply_map_pose` writes that rail into the same field when the course is in 0..255 and the lookup finds it.
A missed lookup leaves the node index.
Pack `1-1` uses rail name `W101`.
Pack `2-1` uses rail name `W201`.

## The loading card names the course

The second boot used the scripting save and pack `1-2`.
The card reads Acorn Plains-2 and Tilted Tunnel.
The banner bytes are `1`, `255`, `255`.
The player is already at `(424, -432, 3000)` with a p-squirrel while that card is up.

## Checks that did not run

The live check used one existing save and course `1-2` on USA 1.3.0.
An empty record was not booted.
An empty record stores 1 at `MainGame+0x1C` and clears the `u16` at `MainGame+0x21E0A`.

These supported versions were not booted:

- USA base disc
- Europe 1.3.0
- Europe base disc
- USA combo pack
- Europe combo pack

Dumps for those versions are on this machine.
Hook `0x021E0288` is the USA 1.3.0 address.
`recomp.py` maps that address for the other builds.
