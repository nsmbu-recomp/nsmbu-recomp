# Game vocabulary for scripts

These pages name places the way players and scripts talk about them.
They map those names to pack tokens, map nodes, status fields, forms, and UI strings.
Host facts such as save bytes and guest addresses stay in [developer/course.md](../developer/course.md).

## Folders

| Folder | Topics |
| --- | --- |
| [world/](world/) | Level tables, `scene` / status, map play |
| [player/](player/) | Saves, slots, Mario forms |
| [input/](input/) | Buttons, sticks, Settings and pause UI |
| [modes/](modes/) | Challenge modes, progress, Luigi U |
| [script/](script/) | `open` / `goto`, regression script index |
| [presentation/](presentation/) | Ultrawide and screenshot layout |

Each folder has its own [README](world/README.md) with a short page list (under [world/](world/), [player/](player/), [input/](input/), [modes/](modes/), [script/](script/), [presentation/](presentation/)).

## Doc tiers

Pages were added in three waves so script authors could start with courses and scenes, then saves and regressions, then side modes and layout.

**Tier 1** — Everyday check wiring: [player/players-and-saves.md](player/players-and-saves.md), [input/controllers-and-input.md](input/controllers-and-input.md), [world/map-play.md](world/map-play.md), [script/script-checks.md](script/script-checks.md).
These map save files, sticks and buttons, map quit, and named scripts in `tools/scripting/`.

**Tier 2** — Systems the listener does not open as a single pack token: [modes/](modes/) (challenge and multiplayer), [modes/progress.md](modes/progress.md), [modes/luigi-u.md](modes/luigi-u.md), [presentation/layouts.md](presentation/layouts.md).
Use them for Boost Rush, Star Coins, Luigi U dumps, and ultrawide playtests.

**Tier 3** — [player/actors.md](player/actors.md): guest **actor profile** ids from `nsmbu.actors()` to enemy and object names (Goomba, Koopa Troopa, Bowser, pipes, and so on).
Tier 1–2 already cover places, scenes, Mario `power_name`, and UI strings; Tier 3 covers every other entity line scripts grep for `profile=`.
Today only rideable Yoshi (`442`) is spelled out in [player/power-ups.md](player/power-ups.md); the actors page will grow from captures, Mario Wiki, and modding-wiki profile lists.

## Pages

| Question | Page |
| --- | --- |
| What is pack `1-1` called on the map? | [levels.md](world/levels.md) |
| What screen or mode is the game in? | [scenes.md](world/scenes.md) |
| What is Flying Squirrel Mario in a script? | [power-ups.md](player/power-ups.md) |
| What do I pass to `overlay_click`? | [menus.md](input/menus.md) |
| Which save file or player does the script use? | [players-and-saves.md](player/players-and-saves.md) |
| What do I pass to `press` / `stick`? | [controllers-and-input.md](input/controllers-and-input.md) |
| How does the overworld quit / Map View work? | [map-play.md](world/map-play.md) |
| Is there already a script for this check? | [script-checks.md](script/script-checks.md) |
| Challenge, Boost Rush, or Coin Battle? | [modes.md](modes/README.md) |
| Star Coins, midway, or checkpoint? | [progress.md](modes/progress.md) |
| Luigi U or a combo disc? | [luigi-u.md](modes/luigi-u.md) |
| Ultrawide or 21:9 screenshots? | [layouts.md](presentation/layouts.md) |
| How do I open a level from a script? | [scripting.md](script/scripting.md) |
| What enemy is `profile=123`? | [actors.md](player/actors.md) |

## Pack token

A **pack** is one course archive.
The token is two numbers with a hyphen: `world-course`.
Examples are `1-1`, `2-4`, and `8-43`.

The token matches:

- the file stem `content/Common/course_res_pack/<pack>.szs`
- `status().pack` in a live script
- `--open <pack>` on launch, with `--save` when you need Mario save file 2 or 3
- `nsmbu.open("<pack>")` and `nsmbu.goto("<pack>")`

The second number is the **course slot** in the file name.
It is not always the small digit printed on the world-map icon.
Tower, castle, ghost house, and secret courses use high slot numbers.
See [Course slot types](world/levels.md#course-slot-types) in [levels.md](world/levels.md).

## World number

World `1` through `9` are the nine overworlds on the main map.
World `1` is Acorn Plains.
The table in [World names](world/levels.md#world-names) lists every world title.

Worlds `11` through `18` are challenge and multiplayer packs.
They use the same `world-course` file pattern but are not normal story nodes.

## Map node name

On the overworld, each stop has a **node name** such as `W102` or `W1T0`.
`nsmbu.exchange({"cmd": "status"})` can return `node_name`.
[Map nodes](world/levels.md#map-nodes) in [levels.md](world/levels.md) explains the pattern.
Course nodes for ordinary levels follow `W` + world digit + two-digit course index, for example `W101` for pack `1-1`.

## Sources

Level display names on this site follow USA disc content at title version 1.3.0.
The [NSMBU Modding Wiki course_res_pack table](https://zenith.nsmbu.net/wiki/Filesystem/content/Common/course_res_pack) is the file list we mirror.
[Mario Wiki](https://www.mariowiki.com/) course and power-up articles match in-game titles.
[Point tables](https://zenith.nsmbu.net/wiki/World_Maps/Point_Tables) on the modding wiki list map node ids.
The [Wii U manual](https://csassets.nintendo.com/noaext/image/private/t_KA_PDF_MIN/manual-WiiU-New_Super_Mario_Bros_U?_a=DATAg1AAZAA0) names forms and items in player language.