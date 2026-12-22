# Refresh the shader course list

Setup compiles the draw states in `recomp/shadercache/courses.nsht`.
[The shader course list](../../recomp/shadercache/README.md) describes that file.
Replace that file after a recording of the courses.
The recording holds program bytes.
Keep it outside the repo.

The debug game has to be built.
The script records in one game until that game stops.
It copies the recording, opens the game again, and starts at the course that was loading.
A course that stops the game twice is skipped.
The script closes the game, then joins the pieces into one recording, before it prints `tour done`.
Delete `/tmp/nsmbu-shader-tour/parts` before a fresh full run.
A second game started by hand replaces the recording file.

## Record the courses

From the repo root:

```bash
mkdir -p /tmp/nsmbu-shader-tour
NSMBU_SHADER_RECORD=/tmp/nsmbu-shader-tour/record.bin \
SHADER_TOUR_LOG=/tmp/nsmbu-shader-tour/tour.log \
SHADER_TOUR_PROGRESS=/tmp/nsmbu-shader-tour/progress.json \
  nsmbu-agent py -s shadertour checks/shader_tour.py
```

The script exits if `NSMBU_HEADSTART`, `NSMBU_SHADER_WARM`, or `NSMBU_BG_SHADERS` is set.
A head start fills the in-memory shader list before play, and a later draw of that shader is not recorded.
The warm step quits before any course.
Fast shader compile can drop a draw before its pipeline is recorded.

`SHADER_TOUR_LIMIT=2` records two courses and stops.
Leave it unset for the full list.

`SHADER_TOUR_FROM=1-46` starts at that pack.
Use it to continue after a stopped run.
Leave the `parts` directory in place.
The script joins those pieces with the new recording.

The script reads the active dump from `game/active`.
It opens each pack in `content/Common/course_res_pack` that `goto` accepts.
`goto` accepts world 1 through 9.
A pack such as `11-1` is in that folder, and `goto` rejects it.
Luigi U packs that are only under `RDashRes` are not in this pass.

The script presses A on the file select until the world map is the scene.
Early presses are dropped, so it keeps confirming the save.
The world map keeps a course-task object, so `nsmbu.status().course` is true there.
`nsmbu.goto` enters a pack from that map.
The scene name can stay `Map` while the course is on screen.
The script waits until `pack` equals the course it opened, then sits on the entrance.
A `nsmbu.goto` call returns `leaving course` when the scene creator is `CourseTask`.
The script calls `nsmbu.goto` again after that.

A shader that the entrance does not draw stays off that tour recording.
The shipped list also keeps later-room draws from noclip fly-throughs.
A full entrance tour alone would drop those draws unless the new recording is merged with the current file.
A later room, a boss, or an effect those visits did not draw still compiles on first use.

`nsmbu.close()` writes the recording.
The game also rewrites the file about every 2 seconds while the tour runs.

The run is done when the log prints `tour done` and `progress.json` has `"phase": "done"`.

## Replace the shipped list

```bash
python3 recomp/shader/shaderprep.py vtemplate \
  /tmp/nsmbu-shader-tour/record.bin \
  recomp/shadercache/courses.nsht
```

`vtemplate` prints the state count and the pipeline count.
The new file starts with the bytes `NSHT0001`.
It holds hashes, vertex layouts, and pipeline settings.
It holds no program bytes.

```bash
python3 -c "print(open('recomp/shadercache/courses.nsht','rb').read(8))"
```

Commit `recomp/shadercache/courses.nsht`.
Leave `record.bin` untracked.

Setup passes `--max 0`.
That compiles the recorded states only.
A higher `--max` copies a recorded register block onto archive programs that share that block, including programs the tour never drew.
Change that bound in `installer/setup.py` only when you want those extra programs in setup.
