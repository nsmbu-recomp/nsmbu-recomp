# Actors and profiles (Tier 3)

Maps guest **actor profile** ids from `nsmbu.actors()` to gameplay names.
Mario `power_name` values stay in [power-ups.md](power-ups.md); packs and scenes stay in [world/](../world/).

Source of truth: `ProfileInfo` in [`vendor/decomp/src/actor/ProfileInfo.cpp`](../../../vendor/decomp/src/actor/ProfileInfo.cpp) (910 ids, USA decomp symbols).
The port mirrors the id the game stores on each actor; scripting reads the same number.

## What `actors()` returns

In course play (`scene=CourseTask`), the listener lists nearby actors.
Each line looks like:

```text
profile=467 x=… y=… z=… vx=… vy=… vz=…
```

The header line may include `power=` and `power_name=` for **player slot 0** (cheat indices in [power-ups.md](power-ups.md)).

```python
import nsmbu

text = nsmbu.actors(limit=32, radius=800)
if "profile=442 " in text:
    print("rideable Yoshi")
print(nsmbu.profile_name(467))  # Goomba
```

Use a trailing space in `profile=` checks when ids share digits (`442` vs `4420`).

## Lookup without the game

```bash
python3 tools/scripting/profile_lookup.py 442 467 696 715
python3 tools/scripting/build_actor_profiles.py   # refresh JSON from decomp
```

Committed catalogs:

- [`actor-profiles.json`](actor-profiles.json) (this folder, for readers)
- [`tools/scripting/nsmbu/actor_profiles.json`](../../../tools/scripting/nsmbu/actor_profiles.json) (loaded by `nsmbu.profile_name`)

## Common course enemies and items

| Profile | English | Decomp symbol |
| --- | --- | --- |
| 442 | rideable Yoshi | `Yoshi` |
| 444 | player character | `PlayerObject` |
| 467 | Goomba | `Kuribo` |
| 468 | Galoomba | `Kakibo` |
| 469 | Paragoomba | `PataKuribo` |
| 512 | Koopa Troopa | `Nokonoko` |
| 524 | Mechakoopa | `MechaKoopa` |
| 558 | Podoboo fireball | `FireBallKeronpa` |
| 574 | Bob-omb | `Kazandan` |
| 591 | Super Mushroom | `Kinoko` |
| 592 | Fire Flower | `FireFlower` |
| 593 | Mini Mushroom | `MameKinoko` |
| 597 | 1-Up Mushroom | `OneUpKinoko` |
| 598 | Super Acorn | `Musasabi` |
| 654 | bubble | `Bubble` |
| 710 | Magikoopa | `Kameck` |
| 758 | Hammer Bro | `Hammer` |
| 766 | Sledge Bro | `MegaHammer` |

## Koopalings, Bowser, and finale (#77, #99, #110, #133)

| Profile | English | Typical context |
| --- | --- | --- |
| 262 | airship warp cannon | `KokoopaShipWarpCannon`; Morton castle chain |
| 693 | Larry Koopa | Larry battle |
| 695 | Lemmy Koopa | Lemmy battle |
| 696 | Morton Koopa | Morton battle ([#133](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/133)) |
| 697 | Morton pillar stack | Morton fight props |
| 699 | Wendy O. Koopa | Wendy battle |
| 701 | Ludwig von Koopa | Ludwig airship ([#110](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/110)) |
| 703 | Iggy Koopa | Iggy battle |
| 706 | Roy Koopa | Roy battle |
| 715 | Bowser | story castles |
| 725 | finale Bowser Jr. | world 8 ([#99](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/99)) |
| 374 | Bowser (finale) | world 8 ([#77](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/77)) |
| 729–734 | Koopaling airships | `KokoopaShip*` on world map / airship packs |

Jr. clown cars and boxing variants use 370–373, 718–719, 820–825; see the JSON for every `Koopa*` symbol.

## Map and UI profiles

`CourseSelect*` ids (854–909) are overworld decorations, not course enemies.
They appear when `scene` is `Map` or `CourseSelect` and the exchange status lists map actors.
Prefer pack and `node_name` from [world/levels.md](../world/levels.md) unless a check targets a specific map prop.

## Reserved ids

Ids whose symbol is a three-digit hex placeholder (`000`–`38F`, and gaps) are unnamed in decomp.
They may be managers, unused slots, or helpers.
The JSON marks them `"group": "reserved"` with no `english` field.

## Related

| Topic | Page |
| --- | --- |
| Player forms | [power-ups.md](power-ups.md) |
| When to probe | [scenes.md](../world/scenes.md) |
| Yoshi spawn script | [script-checks.md](../script/script-checks.md) |
| Full table | [actor-profiles.json](actor-profiles.json) |
| API | [scripting skill](../../../.cursor/skills/scripting/SKILL.md) |