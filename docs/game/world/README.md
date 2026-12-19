# World

Course packs, on-screen **scenes**, and overworld **map** play.
Start here when a script names a level, waits on `status().scene`, or checks map nodes after quit.

| Page | Use when |
| --- | --- |
| [levels.md](levels.md) | Pack token `1-1`, English title, map node `W101`, worlds 1–9, Toad houses, Coin Battle, and challenges |
| [areas-and-entrances.md](areas-and-entrances.md) | `courseN.bin` sub-areas, NextGoto `entrance` ids, pack `8-43` finale |
| [scenes.md](scenes.md) | `Boot`, `Map`, `CourseTask`, banner fields, `wait_scene.py` |
| [map-play.md](map-play.md) | Map View, pause quit, `map_lock`, `leave()`, `--open` return |

Shared tokens (`pack`, world number, node ids) are defined in the [game index](../README.md#pack-token).
