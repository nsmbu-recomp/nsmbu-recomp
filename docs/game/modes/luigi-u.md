# New Super Luigi U and combo packs

Maps **Luigi U** and **combo disc** language to dumps, title flow, and pack files.
Main-game story tables are in [levels.md](../world/levels.md).
Mode menu names are in [modes.md](README.md).

Sources: [combo manual PDF](https://csassets.nintendo.com/noaext/image/private/t_KA_PDF/manual-WiiU-New_Super_Mario_Bros_U_New_Super_Luigi_U?_a=DATAg1AAZAA0); [Mario Wiki — New Super Luigi U](https://www.mariowiki.com/New_Super_Luigi_U).

## Which dump you have

| Product | README id | Title ID (no dashes) | Notes |
| --- | --- | --- | --- |
| USA NSMBU 1.3.0 | `usa-1.3.0` | `0005000010101d00` | canonical addresses in repo |
| Europe NSMBU 1.3.0 | `eu-1.3.0` | `0005000010101e00` | address map in [builds.md](../../developer/builds.md) |
| USA combo (NSMBU + NSLU) | `nsmbu-nslu-usa` | `000500001014b700` | single RPX includes NSLU code |
| Europe combo | `nsmbu-nslu-eu` | `000500001014b800` | same |

Activate with `nsmbu game <id>` and `game/active`.
Scripts and `--open` always use the **active** dump’s archives.

Combo builds use extra address maps (`nsmbu_nslu_usa.json`, `nsmbu_nslu_eu.json`).
USA 1.3.0 alone is the default reference for guest addresses in docs.

## Title flow (player)

On a combo disc the title lets you pick:

- **New Super Mario Bros.
  U** story (Mario, nine worlds in [levels.md](../world/levels.md)).
- **New Super Luigi U** story (Luigi, shorter campaign, different course layouts).

Each side has **three save files** ([players-and-saves.md](../player/players-and-saves.md)).
The manual treats them separately.

**Play with Mii** is NSMBU-only for story on Wii U.
Luigi U co-op can add **Nabbit** (see below).

Scripts on the default `game/scripting-save/` path boot **Mario** story unless you prepared another save.

## Pack token shape (same string, different files)

Luigi U courses still use **`world-course`** names such as `1-1` or `7-7`.
The **English titles differ** from Mario’s list (for example Luigi U reordered worlds).

Many NSLU archives live under **`content/RDashRes/`** (and similar) on combo dumps, not only `content/Common/course_res_pack/`.
The runtime may resolve `rdash://` paths when `RDashMgr` marks NSLU active ([course.md](../../developer/course.md)).

For scripting on a **USA 1.3.0-only** folder, `goto("1-1")` always loads Mario’s `course_res_pack/1-1.szs`.
On a **combo** folder, the same token after you chose Luigi U in the menu loads the Luigi file set.

Always note **which dump** and **which title mode** a screenshot or log came from.

## Luigi differences (gameplay)

| Topic | Luigi U (player-facing) |
| --- | --- |
| Jump | higher, floatier, worse traction (manual / wiki) |
| Mario | does not appear in NSLU story |
| Time limit | 100 seconds per course (Luigi U branding) |
| Map | different layout; same `W###` node style on the Luigi overworld |

The port does not expose a `luigi_mode` flag in `status()`.
Infer mode from save, title scene, or pack content timing.

## Nabbit (Luigi U co-op)

**Nabbit** is a fourth co-op character in **New Super Luigi U** (manual):

- No damage from enemies.
- Cannot use power-ups (except brief Super Star invincibility).
- Cannot ride Yoshi or carry Baby Yoshis.
- Picks up items for 1-Ups at the goal.

Scripts that spawn Yoshi ([spawn_yoshi.py](../../../tools/scripting/checks/spawn_yoshi.py)) target Mario/Luigi/Toad courses on the scripting save, not Nabbit-specific behavior.

## What to run per version

When a change touches guest addresses, hooks, or regional RPX files, check each build the README marks **Supported** or **Partially Supported** that your change can affect ([AGENTS.md](../../../AGENTS.md)).

| Check | Mario USA 1.3.0 | Combo NSLU |
| --- | --- | --- |
| `goto("1-1")` | default regression | run after Luigi U save + menu |
| Address map | main `builds.md` table | `nsmbu_nslu_*` json |
| Shader tour | `course_res_pack` worlds 1–9 | NSLU-only rooms may miss entrance list |

If a combo dump is not on the machine, say which versions you could not run.

## Related pages

| Topic | Page |
| --- | --- |
| Challenge / Coin Battle | [modes.md](README.md) |
| Story level names (Mario) | [levels.md](../world/levels.md) |
| Regional builds | [builds.md](../../developer/builds.md) |
