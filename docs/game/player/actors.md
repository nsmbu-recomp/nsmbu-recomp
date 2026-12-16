# Actors and profiles (Tier 3)

Maps **actor profile** numbers from `nsmbu.actors()` to the names players and issues use for enemies, bosses, and rideables.
Mario forms stay in [power-ups.md](power-ups.md); level and scene context stays in [world/](../world/).

## What `actors()` returns

In a course, the listener lists actors near the player.
Each line looks like:

```text
profile=123 x=… y=… z=… vx=… vy=… vz=…
```

The first line may include `power=` and `power_name=` for **player slot 0** (same indices as the cheats table).
Scripts often test `if "profile=442 " in nsmbu.actors(...)` after spawn or gameplay.

Call `actors()` only when [scenes.md](../world/scenes.md) says the game is in course play (`CourseTask`), not on the title or map.

## Documented profiles

| Profile | Common name | Notes |
| --- | --- | --- |
| 442 | Rideable Yoshi | Cheats spawn; see [power-ups.md — Yoshis](power-ups.md#rideable-and-baby-yoshis) |

## Backlog

A full table will list profile id, wiki name, and example packs where the actor appears.
Sources to merge:

- Captures from `tools/scripting/` checks and `spawn_yoshi.py`-style probes
- [Mario Wiki](https://www.mariowiki.com/) enemy and boss articles
- NSMBU modding wiki actor and profile pages where they match USA 1.3.0

Until a row exists here, keep the numeric `profile=` from a log or screenshot and add a row when the same id is confirmed in a second course.

## Related

| Topic | Page |
| --- | --- |
| Player forms | [power-ups.md](power-ups.md) |
| When to probe | [scenes.md](../world/scenes.md) |
| Example script | [script-checks.md](../script/script-checks.md) (`spawn_yoshi.py`) |
| API | [scripting skill](../../../.cursor/skills/scripting/SKILL.md) |