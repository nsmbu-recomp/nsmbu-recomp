# Hook configuration

Each `.ini` file in this folder groups hooks for one feature.
The recompiler reads every `recomp/hooks/*.ini`.
Every section is one hook at a canonical USA 1.3.0 address.
Each hook has a short comment above its section that describes what it does.

## Syntax

```ini
# hook description
[0252D9C0]
builds = USA_V0 EU_V0
same = true

[02631DD4]  # optional comment
site = true
word = 880A0044
```

A section name is an 8-digit hexadecimal address.
Do not write `@` in a section name.
Set `site = true` when the address is an instruction site inside a function.
Omit `site` or set `site = false` for a function entry.

Optional keys:

- `builds = USA EU` reads this hook only on the listed builds.
  Separate build names with spaces or commas.
  The build names are `USA`, `USA_V0`, `EU`, `EU_V0`, `NSMBU_NSLU_USA`, and `NSMBU_NSLU_EU`.
  A section without `builds` is read on every supported build.
- `site = true` marks the address as an instruction site inside a function.
  `same` is refused on a site.
- `same = true` keeps a function hook on a build whose compiled body differs.
  It says that the replacement was checked against every body.
  `same` is only for function hooks, not sites.
- `word = 880A0044` pins a site to an instruction word.
  The site stays only when the mapped instruction equals that word.
  `word` is only for instruction sites, not function hooks.

Text after `#` is a comment.

The recompiler names every hook by its USA 1.3.0 address.
A function hook becomes `hook_XXXXXXXX`, and the game body becomes `f_XXXXXXXX_orig`.
A site becomes `site_XXXXXXXX`, and generated C calls that site immediately before the original instruction.
A build map shifts the address for other builds.
See [docs/developer/hooks.md](../../docs/developer/hooks.md) for the runtime hook tables and version-specific details.
See [docs/developer/builds.md](../../docs/developer/builds.md) for build maps.
After changing these files, run `just recomp`.

## Files

- `cheats.ini` holds player damage, fall, and boss-demo hooks for Invincible, Noclip, and scripting.
- `course.ini` holds course scenes, transitions, map return, and course HUD hooks.
- `crash_guards.ini` holds crash guards for the unreadable guest null page, missing layout parts, and Mii draws.
- `host_replacements.ini` holds guest calls replaced by native host implementations.
- `input.ini` holds tilt bindings, controller hold/shake quirks, and menu Back handling.
- `interpolation.ini` holds frame interpolation, in-between camera and draw passes, and GamePad screen hooks.
- `map_actor_spawn.ini` holds MapObj-first spawn order during area enter and the per-frame MapActor walk.
- `performance.ini` holds game functions replaced by native versions with identical results (`runtime/src/hooks_*.cpp`).
  NSMBU USA 1.3.0 has no JAudio DSP entry points mapped yet.
- `quick_save.ini` holds quick-save record preservation during map saves and file select.
- `widescreen.ini` holds widescreen HUD placement and camera aspect hooks.
- `world_map_settings.ini` holds the native Settings button in the world-map start and course-select menus.
