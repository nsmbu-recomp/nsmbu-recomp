# Level and map names

Pack tokens, English titles, map labels, and node names for USA 1.3.0.
Use the **pack** column in scripts and `--open`.

## World names

| World | Overworld name |
| --- | --- |
| 1 | Acorn Plains |
| 2 | Layer-Cake Desert |
| 3 | Sparkling Waters |
| 4 | Frosted Glacier |
| 5 | Soda Jungle |
| 6 | Rock-Candy Mines |
| 7 | Meringue Clouds |
| 8 | Peach's Castle |
| 9 | Superstar Road |

## Course slot types

The second number in a pack is the **course slot** in `course_res_pack`.
The map icon text uses a short label for some slots.

| Slot range | Map label pattern | Role |
| --- | --- | --- |
| `1`–`9` | `W-<n>` | numbered stage |
| `13`–`17` | secret icons (for example `1-Blooper`) | secret exits |
| `20` | `W-Ghost House` | ghost house |
| `21` | `W-Tower` | tower |
| `22` | `W-Tower` (second tower, world 6 only) | tower |
| `23` | `W-Castle` | castle |
| `37` | airship | airship (worlds 5 and 7) |
| `42`–`43` | final castle chain (world 8) | ending |

Full slot semantics are on the [modding wiki](https://zenith.nsmbu.net/wiki/Filesystem/content/Common/course_res_pack#Internal_Course_ID_Types).

## Map nodes

Story course stops on the overworld use ids from `pointW*.csv` inside `course_select/CS_W*.szs`.

| Pattern | Example | Typical pack |
| --- | --- | --- |
| `W<w><nn>` | `W101`, `W205` | `w-nn` when the stop is a plain stage (`1-1`, `2-5`) |
| `W<w>T0` | `W1T0` | tower slot (`1-21`) |
| `W<w>C0` | `W1C0` | castle exit to the next world |
| `W<w>M0` | `W1M0` | start-of-world mushroom house cluster |
| `W<w>S0` | `W1S0` | secret-world pipe |
| `F…` | `F001` | route-only or ambush helpers (not a pack token) |

When `status().pack` is `1-2`, `node_name` is usually `W102`.
Towers and castles on the same world use `T0` / `C0` node ids while the pack token stays `1-21` or `1-23`.

[Point tables](https://zenith.nsmbu.net/wiki/World_Maps/Point_Tables) list every node per world.

---

## World 1 (Acorn Plains)

| Pack | Map label | English name | Notes |
| --- | --- | --- | --- |
| `1-1` | 1-1 | Acorn Plains Way | first level |
| `1-2` | 1-2 | Tilted Tunnel | secret exit |
| `1-3` | 1-3 | Yoshi Hill | |
| `1-4` | 1-4 | Mushroom Heights | |
| `1-5` | 1-5 | Rise of the Piranha Plants | |
| `1-13` | 1-Blooper | Blooper's Secret Lair | secret |
| `1-21` | 1-Tower | Crushing-Cogs Tower | |
| `1-23` | 1-Castle | Lemmy's Swingback Castle | |

## World 2 (Layer-Cake Desert)

| Pack | Map label | English name | Notes |
| --- | --- | --- | --- |
| `2-1` | 2-1 | Stone-Eye Zone | |
| `2-2` | 2-2 | Perilous Pokey Cave | |
| `2-3` | 2-3 | Fire Snake Cavers | |
| `2-4` | 2-4 | Spike's Spouting Sands | secret exit |
| `2-5` | 2-5 | Dry Desert Mushrooms | |
| `2-6` | 2-6 | Blooming Lakitus | |
| `2-14` | 2-Ice | Piranha Plants on Ice | secret |
| `2-21` | 2-Tower | Stoneslide Tower | |
| `2-23` | 2-Castle | Morton's Compactor Castle | |

## World 3 (Sparkling Waters)

| Pack | Map label | English name | Notes |
| --- | --- | --- | --- |
| `3-1` | 3-1 | Waterspout Beach | |
| `3-2` | 3-2 | Tropical Refresher | |
| `3-3` | 3-3 | Above the Cheep Cheep Seas | |
| `3-4` | 3-4 | Urchin Shoals | |
| `3-5` | 3-5 | Dragoneel's Undersea Grotto | |
| `3-15` | 3-Beanstalk | Skyward Stalk | secret |
| `3-20` | 3-Ghost House | Haunted Shipwreck | secret exit |
| `3-21` | 3-Tower | Giant Skewer Tower | |
| `3-23` | 3-Castle | Larry's Torpedo Castle | |

## World 4 (Frosted Glacier)

| Pack | Map label | English name | Notes |
| --- | --- | --- | --- |
| `4-1` | 4-1 | Spinning-Star Sky | |
| `4-2` | 4-2 | Cooligan Fields | |
| `4-3` | 4-3 | Prickly Goombas! | |
| `4-4` | 4-4 | Scaling the Mountainside | |
| `4-5` | 4-5 | Icicle Caverns | |
| `4-16` | 4-Fliprus | Fliprus Lake | secret |
| `4-20` | 4-Ghost House | Swaying Ghost House | secret exit |
| `4-21` | 4-Tower | Freezing-Rain Tower | |
| `4-23` | 4-Castle | Wendy's Shifting Castle | |

## World 5 (Soda Jungle)

| Pack | Map label | English name | Notes |
| --- | --- | --- | --- |
| `5-1` | 5-1 | Jungle of the Giants | |
| `5-2` | 5-2 | Bridge over Poisoned Waters | secret exit |
| `5-3` | 5-3 | Bramball Woods | |
| `5-4` | 5-4 | Painted Swampland | secret exit |
| `5-5` | 5-5 | Deepsea Ruins | secret exit |
| `5-6` | 5-6 | Seesaw Bridge | |
| `5-7` | 5-7 | Wiggler Stampede | |
| `5-17` | 5-Parabeetle | Flight of the Para-Beetles | secret |
| `5-20` | 5-Ghost House | Which-Way Labyrinth | |
| `5-21` | 5-Tower | Snake Block Tower | |
| `5-23` | 5-Castle | Iggy's Volcanic Castle | |
| `5-37` | airship | The Mighty Cannonship | |

## World 6 (Rock-Candy Mines)

| Pack | Map label | English name | Notes |
| --- | --- | --- | --- |
| `6-1` | 6-1 | Fuzzy Clifftop | |
| `6-2` | 6-2 | Porcupuffer Falls | |
| `6-3` | 6-3 | Waddlewing's Nest | |
| `6-4` | 6-4 | Light Blocks, Dark Tower | |
| `6-5` | 6-5 | Walking Piranha Plants! | secret exit |
| `6-6` | 6-6 | Thrilling Spine Coaster | |
| `6-7` | 6-7 | Shifting-Floor Cave | |
| `6-21` | 6-Tower | Grinding-Stone Tower | secret exit |
| `6-22` | 6-Tower | Screwtop Tower | second tower |
| `6-23` | 6-Castle | Roy's Conveyor Castle | |

## World 7 (Meringue Clouds)

| Pack | Map label | English name | Notes |
| --- | --- | --- | --- |
| `7-1` | 7-1 | Land of Flying Blocks | |
| `7-2` | 7-2 | Seesaw Shrooms | |
| `7-3` | 7-3 | Switchback Hill | |
| `7-4` | 7-4 | Bouncy Cloud Boomerangs | |
| `7-5` | 7-5 | A Quick Dip in the Sky | |
| `7-6` | 7-6 | Snaking above Mist Valley | |
| `7-20` | 7-Ghost House | Spinning Spirit House | secret exit |
| `7-21` | 7-Tower | Slide Lift Tower | |
| `7-23` | 7-Castle | Ludwig's Clockwork Castle | |
| `7-37` | airship | Boarding the Airship | |

## World 8 (Peach's Castle)

| Pack | Map label | English name | Notes |
| --- | --- | --- | --- |
| `8-1` | 8-1 | Meteor Moat | secret exit |
| `8-2` | 8-2 | Magma-River Cruise | |
| `8-3` | 8-3 | Rising Tides of Lava | |
| `8-4` | 8-4 | Firefall Cliffs | secret stage |
| `8-42` | final castle | Red-Hot Elevator Ride | |
| `8-43` | final castle | The Final Battle | four areas; see [areas-and-entrances.md](areas-and-entrances.md#pack-8-43--the-final-battle) |

## World 9 (Superstar Road)

| Pack | Map label | English name | Notes |
| --- | --- | --- | --- |
| `9-1` | 9-1 | Spine-Tingling Spine Coaster | |
| `9-2` | 9-2 | Run for It | |
| `9-3` | 9-3 | Swim for Your Life! | |
| `9-4` | 9-4 | Hammerswing Caverns | |
| `9-5` | 9-5 | Spinning Platforms of Doom | |
| `9-6` | 9-6 | Fire Bar Cliffs | |
| `9-7` | 9-7 | Lakitu! Lakitu! Lakitu! | |
| `9-8` | 9-8 | Pendulum Castle | |
| `9-9` | 9-9 | Follow That Shell! | needs all Star Coins |

---

## Special packs (not overworld stages)

| Pack | Role |
| --- | --- |
| `1-39` | title screen |
| `1-41` | credits |
| `1-46` | Boost Rush results |
| `11-1` … `11-8` | Coin Battle (`Coin-1` … `Coin-8`) |
| `12-*` | Time Attack challenges |
| `13-*` | Coin collection challenges |
| `14-*` | 1-Up Rally challenges |
| `15-*` | Special challenges |
| `16-*` | Boost Mode challenges |
| `17-*` | Boost Mode and Special mixes |
| `18-*` | more Special and 1-Up Rally |

Toad houses, ambushes, and unused slots share the `25`–`57` slot ranges on each world.
They have a `.szs` file but no separate row on the tables above.
See the [full file list](https://zenith.nsmbu.net/wiki/Filesystem/content/Common/course_res_pack).
Mode menus and scripting limits for `11-*`–`18-*` are in [modes.md](../modes/README.md).

## Quick examples

| You say | Pack | Node (typical) |
| --- | --- | --- |
| 1-1 | `1-1` | `W101` |
| first desert level | `2-1` | `W201` |
| Tilted Tunnel | `1-2` | `W102` |
| Lemmy | `1-23` | `W1C0` area |
| Bowser finale | `8-43` | world 8 castle chain |
| superstar 9-7 | `9-7` | Superstar Road |

Scripting calls are in [scripting.md](../script/scripting.md).
Status and map waits are in [scenes.md](scenes.md).
Bytes behind `CourseInfo` are in [course.md](../../developer/course.md#pack-name).