# Picture layout for scripts

Maps **aspect ratio and ultrawide** choices to what you see in screenshots.
Settings detail stays in [aspect-ratio.md](../../features/aspect-ratio.md).

Past layout bugs: GitHub [#24](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/24), [#30](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/30), [#38](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/38).

## What changes for scripts

`nsmbu.screenshot()` and `nsmbu.picture()` capture the **TV window** after port scaling.
They do not read aspect settings separately.
Set layout **before** `open()` when a check cares about framing.

| Player choice | Settings / env | Script impact |
| --- | --- | --- |
| Original 16:9 | default | matches Wii U TV framing |
| 21:9 ultrawide | **Aspect ratio** → `21:9`, stretch **off** | more horizontal view; title/file/map UI tests |
| Match window | **Match window** | follows desktop window shape |
| One-shot boot | `NSMBU_ASPECT=21:9` | same as aspect setting for that process |

Stretch **on** (default) scales the 16:9 picture to fill the shape.
Stretch **off** widens the camera frustum (experimental).
Ultrawide regressions use stretch **off** so UI and map layouts are tested at true wider aspect.

## Screens that broke historically

Automated and manual checks focus on:

| Screen | Why |
| --- | --- |
| Title | character parade and hill ([`widescreen-title`](../../developer/automation.md)) |
| File select | layout panes and confirm buttons ([#101](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/101) mod layout) |
| World map | side bars, **Map View**, prompts ([`widescreen-map-ui`](../../developer/automation.md)) |
| Course HUD | usually 16:9-safe; internal resolution is separate |

`status().scene` tells you which screen to name in the filename (`Title`, `FileSelect`, `CourseSelect`, …).
See [scenes.md](../world/scenes.md).

## Suggested script pattern (21:9)

Launch with env vars, then boot as usual:

```bash
NSMBU_ASPECT=21:9 NSMBU_ASPECT_STRETCH=0 nsmbu-agent py -s wide checks/status.py -- Title
```

Confirm stretch-off in Settings when the env var is not enough for your session.

Compare screenshots only at the same aspect and resolution scale.
`NSMBU_RES_SCALE` changes pixel size, not aspect logic ([internal-resolution.md](../../features/internal-resolution.md)).

## Host tests without a live game

`ctest -R tv_stretch` covers stretch math on the host.
Use it with playtests when a dump is available.

## Related pages

| Topic | Page |
| --- | --- |
| Ultrawide settings | [aspect-ratio.md](../../features/aspect-ratio.md) |
| Playtest names | [script-checks.md](../script/script-checks.md) |
| Scene names | [scenes.md](../world/scenes.md) |
