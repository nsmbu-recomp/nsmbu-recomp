# Power-up forms

Maps Mario-family **forms** from guides and the manual to script fields and Settings cheats.
Baby Yoshis and rideable Yoshi are separate; see [Rideable and baby Yoshis](#rideable-and-baby-yoshis).

Sources: [Mario Wiki — NSMBU power-ups](https://www.mariowiki.com/New_Super_Mario_Bros._U#Power-ups), [Nintendo Wii U manual — Power-ups](https://csassets.nintendo.com/noaext/image/private/t_KA_PDF_MIN/manual-WiiU-New_Super_Mario_Bros_U?_a=DATAg1AAZAA0).

## Player forms (cheat index)

The port stores one **power index** per player (`0`–`8`).
Cheats and `nsmbu.actors()` use the same index and `power_name` string.

| Index | `power_name` | Cheats tab button | Usual item | Mario Wiki form name |
| --- | --- | --- | --- | --- |
| 0 | `small` | Small | (hit or start small) | Small Mario |
| 1 | `normal` | Super | Super Mushroom | Super Mario |
| 2 | `fire` | Fire | Fire Flower | Fire Mario |
| 3 | `mini` | Mini | Mini Mushroom | Mini Mario |
| 4 | `propeller` | Propeller | Propeller Mushroom | Propeller Mario |
| 5 | `penguin` | Penguin | Penguin Suit | Penguin Mario |
| 6 | `ice` | Ice | Ice Flower | Ice Mario |
| 7 | `squirrel` | Squirrel | Super Acorn | Flying Squirrel Mario |
| 8 | `p-squirrel` | P-Acorn | P-Acorn | Flying Squirrel Mario (unlimited flight in level) |

Flying Squirrel Mario from a **Super Acorn** matches index `7` (`squirrel`).
**P-Acorn** matches index `8` (`p-squirrel`).
The manual groups both under squirrel movement; only P-Acorn lasts for the whole level.

Super Star invincibility is a **cheat toggle**, not a row in this table.
Use **Super Star** under [menus.md](../input/menus.md#cheats-tab).

## Read the current form

Inside a course, with player 1 present:

```python
text = nsmbu.actors(limit=8, radius=500)
print(text)
# power=7 power_name=squirrel
# profile=… x=…
```

`power` and `power_name` come from player slot 0.
They are omitted when no player is in the course.

## Set the form from a script

Open Settings → Cheats, enable cheats, then click a power button by **visible label**:

```python
import nsmbu

nsmbu.overlay_open("cheats")
nsmbu.overlay_click("Enable cheats")
nsmbu.overlay_click("Squirrel")   # Flying Squirrel Mario
```

Labels must match the Cheats tab exactly: `Small`, `Super`, `Fire`, `Mini`, `Propeller`, `Penguin`, `Ice`, `Squirrel`, `P-Acorn`.
Cheat controls are listed in [menus.md](../input/menus.md#cheats-tab).

The click queues `request_power(index)` in the guest.
Give the course a few frames before you read `power_name` again.

## Gameplay notes for scripts

| Form | Script-relevant behavior |
| --- | --- |
| Small | one hit ends the life |
| Mini | fits small pipes; weak attacks |
| Squirrel | glide and cling; first-world common power |
| P-squirrel | same moves; does not expire until level end |
| Fire / Ice | projectile attacks |
| Penguin | ice swim and slide |
| Propeller | single mid-air burst until landing |

These notes are for choosing a form in a test.
They are not full mechanic docs.

## Rideable and baby Yoshis

| Kind | Gameplay | Script hook |
| --- | --- | --- |
| Rideable Yoshi | egg hatch; can leave the level on foot | Cheats → **Yoshi by player 1**; see `tools/scripting/spawn_yoshi.py` |
| Balloon Baby Yoshi | float; carried; map in worlds 1 and 3 | map pickup, not a `power_name` |
| Bubble Baby Yoshi | bubbles turn enemies to coins/items | map in worlds 4 and 6 |
| Glowing Baby Yoshi | lights dark areas | only inside certain courses |

Rideable Yoshi in memory is often detected by **actor profile `442`** near the player:

```python
if "profile=442 " in nsmbu.actors(limit=64, radius=3000):
    print("Yoshi present")
```

Baby Yoshis use other actor profiles.
The port does not map every enemy name to `profile` in this doc.
Use `nsmbu.actors()` after you know the profile from a capture.

[Baby Yoshi — Mario Wiki](https://www.mariowiki.com/Baby_Yoshi) lists the three colors and abilities.

## Related pages

| Topic | Page |
| --- | --- |
| Cheats overlay strings | [menus.md](../input/menus.md) |
| When `actors()` is valid | [scenes.md](../world/scenes.md) |
| Which course allows Yoshi resources | [levels.md](../world/levels.md) (for example `1-3` Yoshi Hill) |
| Other actor profiles | [actors.md](actors.md) |