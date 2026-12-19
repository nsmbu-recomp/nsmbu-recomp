# Players and save files

Maps **who is playing** and **which save** a script uses.
Pack and map names are in [levels.md](../world/levels.md).
Input names are in [controllers-and-input.md](../input/controllers-and-input.md).

Sources: [NSMBU manual — saving and players](https://csassets.nintendo.com/noaext/image/private/t_KA_PDF_MIN/manual-WiiU-New_Super_Mario_Bros_U?_a=DATAg1AAZAA0); [Mario Wiki — playable characters](https://www.mariowiki.com/New_Super_Mario_Bros._U#Playable_characters).

## Story save files (Mario adventure)

On the file-select screen you pick one of **three** profile slots.
Each slot is a separate story progress file.

| Player label | Launch flag | `status().file` when known |
| --- | --- | --- |
| Save file 1 (first icon) | default, or `--save 1` | `0` |
| Save file 2 | `--save 2` | `1` |
| Save file 3 | `--save 3` | `2` |

`--open 1-2 --save 2` applies save file 2, then enters pack `1-2`.
Do not append `:2` to the pack name.
The CLI rejects `1-2:2` and tells you to use `--save`.

```bash
nsmbu run -- --open 1-2 --save 2
python tools/scripting/status.py -s play 1-2   # still uses save file 1 unless the launch passed --save
```

`session.goto("map")` loads the overworld for the **current** open-file index the game already selected (default file 1).

The scripting seed save under `game/scripting-save/` is one fixed progress snapshot.
It is not a substitute for naming which of the three profile files you intended unless you copy a different save into that folder first.

## Save-state slots (portable states)

Separate from the three story files:

| Token | Meaning |
| --- | --- |
| `1` through `5` alone on `nsmbu run` | load portable save-state **slot** after boot |
| `slotN.bin` | developer save state files (do not attach to GitHub issues) |

You cannot pass a slot number and a course pack on one launch.
`tools/lib/slot.py` enforces “slot **or** pack.”

## Playable characters (multiplayer)

In **Story Mode** single-player you are **Mario**.
Up to four Wii Remotes or Pro Controllers can join in a course.
The GamePad player in retail multiplayer uses **Boost Mode** (place blocks), not a running character.

| Character | Multiplayer role |
| --- | --- |
| Mario | player 1 in single-player |
| Luigi | players 2–4 |
| Yellow Toad | players 2–4 |
| Blue Toad | players 2–4 |
| Mii | Challenge, Boost Rush, and Coin Battle only (manual) |

Cheats and spawn helpers say **player 1**.
That is guest index **0** (Mario in single-player on the scripting save).

## Players on the overworld

Full status can return `map_players`.
That is how many characters are active on the map.

`map_exit_open.py` waits until `map_players` is at least 1 before it treats the map as settled.
Use the same field when you script a multiplayer map check.

## Title and file-select prompts

The title may ask for a **Wii Remote button** (for example “Press 2!”) while keyboard or a Pro pad still works in courses.
The game decides that from whether player 1 is the **GamePad** or a **Pro** channel.
The boot cards and pause **Change Controller** set that choice.
With the GamePad screen off, the port can restore the GamePad player flag so the south face button counts as **A** on the title.

If face buttons do nothing on the title or file select but work in a level:

1. Pick **1 Player / Wii U GamePad** on the boot cards.
2. Try keyboard **A** / **Enter** for file select.
3. See [controllers-and-input.md](../input/controllers-and-input.md).

Past reports: GitHub [#103](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/103) (title with GamePad off), [#105](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/105) / [#114](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/114) (file-select confirm acted like Back).

## Luigi U and combo copies

The combo disc has **three story files per game mode** (NSMBU and New Super Luigi U).
See [luigi-u.md](../modes/luigi-u.md) for title flow, `RDashRes`, and version checks.

## Related pages

| Topic | Page |
| --- | --- |
| Map after quit | [map-play.md](../world/map-play.md) |
| Regression scripts | [script-checks.md](../script/script-checks.md) |
| `open` and `--save` | [scripting.md](../script/scripting.md) |
