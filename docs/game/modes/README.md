# Modes

This folder is **Tier 2**: game modes, progress, and Luigi U that scripts usually reach through menus, not `goto("11-1")`.

| Page | Use when |
| --- | --- |
| This file (below) | Story vs Challenges, Boost Rush, Coin Battle; `open` world 1–9 limits |
| [progress.md](progress.md) | Midway flags, Star Coins, Quick Save, `cp`, banner |
| [luigi-u.md](luigi-u.md) | Combo disc, NSLU, `RDashRes`, regional builds |

## Game modes

Maps **mode names from the manual** to pack prefixes and what scripting can open today.
Story level tables are in [levels.md](../world/levels.md).

Sources: [NSMBU manual — Story, Challenges, Boost Rush, Coin Battle](https://csassets.nintendo.com/noaext/image/private/t_KA_PDF_MIN/manual-WiiU-New_Super_Mario_Bros_U?_a=DATAg1AAZAA0); [Gematsu — Challenge / Coin Battle / map](https://www.gematsu.com/2012/10/new-super-mario-bros-us-modes-and-features-detailed); [Prima — Boost Rush and Coin Battle](https://primagames.com/eguides/new-super-mario-bros-u-eguide/essentials/extra-modes/challenges-boost-rush-and-coin-battle).

## What `open` and `goto` accept

`nsmbu.open("W-C")`, `nsmbu.goto("W-C")`, and `--open W-C` parse **one-digit world** `1`–`9` and course `1`–`256`.

| Token shape | Scripting |
| --- | --- |
| `1-1` … `9-9` | supported (story and superstar packs in `course_res_pack`) |
| `11-1`, `12-3`, `18-8` | **not** supported (world number must be a single digit `1`–`9`) |
| `title`, `map`, `fileselect` | place keywords in [scripting.md](../script/scripting.md) |

Challenge and coin archives still live under `content/Common/course_res_pack/` (see [levels.md — Special packs](../world/levels.md#special-packs)).
Boot them through the in-game mode menus, not `goto("11-1")`.

`shader_tour.py` only walks packs `goto` accepts (worlds 1–9).
See [shader-tour.md](../../developer/shader-tour.md).

## Story Mode

**Set out on an adventure to rescue Princess Peach.**

- Nine overworld worlds plus Superstar Road (`9-*`).
- Three save files per game (see [players-and-saves.md](../player/players-and-saves.md)).
- Saves after tower and castle clears; **Quick Save** on the map (manual).
- Up to four controllers in courses; GamePad-only player uses **Boost Mode** in retail multiplayer.

This is what almost all `tools/scripting/` checks use.
Collectibles and midway flags: [progress.md](progress.md).

## Challenges

**Pit yourself against specialized courses** (time attack, coin collection, 1-Up rally, special rules, Boost Mode two-player).

| Pack prefix | Manual category | Examples in filenames |
| --- | --- | --- |
| `12-*` | Time Attack | The Boo Ballet, Full Speed Ahead |
| `13-*` | Coin Collection | Triple-Jump for Coins, 200 Clifftop Coins |
| `14-*` | 1-Up Rally | Stone-Eye Koopas, Penguin Bowling |
| `15-*` | Special | Mole to Goal Returns, Bubble Up |
| `16-*` | Boost Mode (two players) | Fuzzy Alert!, Icicle Falls |
| `17-*` | Boost Mode + Special mix | Three-Legged Lava Race |
| `18-*` | More Special / 1-Up | Bullet Bill 1-Up Bounce |

Medals and replay movies are saved inside the mode.
The port does not expose challenge progress in `status()`.

**Play with Mii** appears in Challenges, Boost Rush, and Coin Battle (not in vanilla NSMBU story on Wii U).

## Boost Rush

**Play through a group of courses as fast as you can** (1–5 players).
Coin pickups increase scroll speed.
Boost Blocks from the GamePad player can help or hinder.

Result screen archive: pack `1-46` (not a playable stage token for regressions).
Unlock packs by story progress (manual).

## Coin Battle

**Compete for the most coins** (2–5 players).
Pack files use prefix **`11-1` … `11-8`**.
The Mods tab shows **Coin Courses-1** … **Coin Courses-8**.
The [Zenith file list](https://zenith.nsmbu.net/wiki/Filesystem/content/Common/course_res_pack) uses **Coin-1** … **Coin-8**.
**Coin Edit** layouts save only inside this mode.

Scripts cannot `goto` these tokens today.
Use multiplayer menu flow by hand if you must capture them.

## Boost Mode (GamePad helper)

While others play with Wii Remotes or Pro Controllers, one player can use the GamePad to place **Boost Blocks** in Story, Boost Rush, and Coin Battle.
Pick **1-5 Players** on the boot cards for that split.
The GamePad then does not control Mario.
GamePad touch still places Boost Blocks.
This is not a separate `goto` place.
The port does not script Boost Block placement.

## New Super Luigi U (combo)

Luigi-led story is a **separate mode** on the title for combo discs.
Pack strings look the same (`1-1`, …) but files often come from **`RDashRes`**, not the main story list.
See [luigi-u.md](luigi-u.md).

## Related pages

| Topic | Page |
| --- | --- |
| Story level names | [levels.md](../world/levels.md) |
| NSLU dump and builds | [luigi-u.md](luigi-u.md) |
| Save files | [players-and-saves.md](../player/players-and-saves.md) |
