# Course areas and entrances

A single **pack** (for example `8-43`) can hold more than one playable **area**.
Each area is one `courseN.bin` file inside the pack archive (`course1.bin` through `course4.bin`).
Warps, pipes, doors, and boss entries move the game between those files.

An **entrance** is a **NextGoto** record inside one area file.
The modding wiki calls the same thing an entrance; decomp sources use the name `NextGoto`.
Each entrance has a numeric **id** (0–255) that scripts pass as `entrance=`.

Pack tokens and map names stay in [levels.md](levels.md).
`open`, `goto`, and CLI flags are in [scripting.md](../script/scripting.md).

## Script and launch API

| Argument | Meaning |
| --- | --- |
| `area` | 1–4 → `course1.bin` … `course4.bin` inside the pack |
| `entrance` | NextGoto **id** inside that file (required whenever `area` is set) |

```python
session = nsmbu.session("play")
session.open("8-43", area=3, entrance=11)
session.goto("8-43", area=3, entrance=11)
```

```bash
nsmbu run -- --open 8-43 --area 3 --entrance 11
```

Rules:

- `entrance` without `area` still opens the pack, but uses `course1.bin`.
- `area` without `entrance` is rejected.
- World–course tokens for `open` / `goto` stay limited to story worlds **1–9** (see [game index](../README.md#pack-token)).

The port arms a story checkpoint before `setCourse_Story` so the course loads with enter type 2 and the requested file plus NextGoto.
Host details are in [Opening a course](../../developer/course.md#opening-a-course) and `nsmbu_set_story_entrance` in `runtime/src/hooks/cs_probe.cpp`.

## Status fields (do not confuse names)

| Field | Where | Meaning |
| --- | --- | --- |
| `area` (script kwarg) | `open` / `goto` | Which `courseN.bin` to use (1–4) |
| `entrance` (script kwarg) | `open` / `goto` | NextGoto id inside that file |
| `area` (JSON status) | `nsmbu.exchange({"cmd": "status"})` | **Bool**: `AreaTask` is live (`true` when gameplay has mounted an area) |
| `course` (JSON status) | same | **Bool**: `CourseTask` is active |
| `course_file` (JSON status) | same | 1–4 for the live `courseN.bin` from `CourseInfo` |
| `entrance` (JSON status) | same | Live NextGoto id from `CourseInfo` |
| `area_no` (JSON status) | same | In-file area number from `CourseInfo` (not the bool `area`) |

Regression scripts such as `bowser_bridge.py` wait until `pack` matches, `course` is true, and exchange `area` is true.
That pattern means “the sub-level is mounted,” not “you are in course file 3.”
See [scenes.md](scenes.md#course-and-map-flags).

## NextGoto types (common)

Types come from `NextGoto::Type` in vendored `CourseData.h`.
Only a few matter for directed opens:

| Type value | Name | Typical use |
| --- | --- | --- |
| 0 | Normal | Map enter default spawn |
| 1 | Checkpoint | Midway / respawn |
| 23 | Boss | Boss entry (demo create) |
| 24 | BossWalk | Boss entry (walk-in) |

Directed opens that land on a **Boss** or **BossWalk** entrance can leave Mario in `DemoCreate` with no visible model.
Retail play finishes the demo before fighting; a cold `--open` may not.
Prefer **Normal** or **Checkpoint** entrances for automation unless the script drives the full demo chain.

## Pack `8-43` — The Final Battle

USA 1.3.0 layout inside `course_res_pack/8-43.szs`.
English title: **The Final Battle** ([levels.md](levels.md#world-8-peachs-castle)).

Retail flow: castle front (area 1) → bridge / tower transition (area 2) → final arena (area 3).
Area 4 is a short post-credits room.

### Area 1 — `course1.bin` (castle approach)

| Entrance id | Type | Position (bin x, y) | Notes |
| --- | --- | --- | --- |
| 0 | Normal | 432, 640 | Default map enter |
| 1 | Checkpoint | 7536, 704 | Midway on the approach |
| 2 | DoorExit | 6480, 640 | Door (non-enterable from this side) |
| 4 | — | 7760, 704 | Warp to **area 2**, entrance **5** |

### Area 2 — `course2.bin` (bridge)

| Entrance id | Type | Position (bin x, y) | Notes |
| --- | --- | --- | --- |
| 5 | Normal | 496, 672 | Entry from area 1 |
| 6 | PipeUp | 2680, 576 | Pipe to **area 3**, entrance **7** (BossWalk / FinalBoss create) |
| 10 | PipeUp | 2680, 560 | Pipe to **area 3**, entrance **11** (checkpoint) |

Bridge Bowser and Jr use profiles **715** / **689** and related ids on this area.
The issue **#77** check does not need to clear the bridge when you open area 3 directly.

### Area 3 — `course3.bin` (final arena)

| Entrance id | Type | Position (bin x, y) | Script use |
| --- | --- | --- | --- |
| 7 | BossWalk | 384, 976 | **Avoid** for `open` / `goto`: Mario stays invisible on directed boot |
| 11 | Checkpoint | 1664, 752 | **Use** for automation: normal create, Mario draws |

Boss actors in this area:

| Profile | Role |
| --- | --- |
| 374 | FinalKoopa (arena Bowser) |
| 725 | FinalKoopaJr |

Other profiles watched in `bowser_bridge.py`: 714, 715, 689, 690, 691, 716, 265.

Recommended scripted entry (skips bridge Bowser):

```python
session = nsmbu.session("bowser77")
session.open("8-43", area=3, entrance=11)
```

Spawn is near bin (384, 976) after the checkpoint places Mario on the arena floor (live **y** ≈ −976).
Walking right reaches FinalKoopa near bin **x** ≈ 2768.

### Area 4 — `course4.bin`

| Entrance id | Type | Position (bin x, y) | Notes |
| --- | --- | --- | --- |
| 0 | Normal | 224, 464 | Post-finale room; not used by current regression scripts |

### Scripts and checks

| Script | Session | What it proves |
| --- | --- | --- |
| `tools/scripting/bowser_bridge.py` | `-s bowser77` | Area 3 loads; profile **374** or **725** appears ([#77](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/77)) |
| `tools/scripting/bowser_arena_hold.py` | `-s bowser77` | Same open, leaves the game running for manual capture |

See [script-checks.md](../script/script-checks.md).

## Other packs

Most story packs only use **area 1** (`course1.bin`) with entrance **0** from the world map.
Multi-area packs are usually castles, airships, or finales.
When you need ids for another pack, read NextGoto block 7 from the `courseN.bin` inside that `.szs`.

External references:

- [NSMBU level / area file format](https://nintendo-formats.com/games/nsmbu/level.html) (block layout and entrance struct)
- [course_res_pack file list](https://zenith.nsmbu.net/wiki/Filesystem/content/Common/course_res_pack)

## Finding ids in a dump

1. Locate `content/Common/course_res_pack/<pack>.szs` in the active game folder (`game/usa-1.3.0/`, etc.).
2. Extract the inner `course/courseN.bin` files (Yaz0 → SARC).
3. Read block **7** (entrances): 15 big-endian offset/size pairs at the file start; block index 6 points at `0x18`-byte NextGoto entries.

The **id** field inside each entry is the `entrance=` value for that **area** number `N`.