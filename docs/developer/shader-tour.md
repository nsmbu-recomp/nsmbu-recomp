# Refresh the shader course list

Setup compiles the draw states in `tools/shadercache/courses.nsht`. Replace that file after a recording of the courses. The recording holds program bytes. Keep it outside the repo.

The debug game has to be built. One game process records the whole list. A second process starts an empty list and replaces the file.

## Record the courses

From the repo root:

```bash
mkdir -p /tmp/nsmbu-shader-tour
NSMBU_SHADER_RECORD=/tmp/nsmbu-shader-tour/record.bin \
SHADER_TOUR_LOG=/tmp/nsmbu-shader-tour/tour.log \
SHADER_TOUR_PROGRESS=/tmp/nsmbu-shader-tour/progress.json \
  just scripting -s shadertour tools/scripting/shader_tour.py
```

The session name `shadertour` matches `SESSION` in `tools/scripting/shader_tour.py`.

The script exits if `NSMBU_HEADSTART`, `NSMBU_SHADER_WARM`, or `NSMBU_BG_SHADERS` is set. A head start fills the in-memory shader list before play, and a later draw of that shader is not recorded. The warm step quits before any course. Fast shader compile can drop a draw before its pipeline is recorded.

`SHADER_TOUR_LIMIT=2` records two courses and stops. Leave it unset for the full list.

The script reads the active dump from `game/active`. It opens each pack in `content/Common/course_res_pack` that `goto` accepts. `goto` accepts world 1 through 9. A pack such as `11-1` is in that folder, and `goto` rejects it. Luigi U packs that are only under `RDashRes` are not in this pass.

The script sits on the world map, then on each course entrance. Wait for scene `CourseTask` and the same `pack`. `status().course` stays true on the world map while a course task exists, so the scene name is the check. The first `goto` from inside a course returns `leaving course`. The script calls `goto` again after that scene ends.

A shader that the entrance does not draw stays off the list. A later room, a boss, or an effect you have not seen yet still compiles on first use.

`close()` writes the recording. The game also rewrites the file about every 2 seconds while the tour runs.

The run is done when the log prints `tour done` and `progress.json` has `"phase": "done"`.

## Replace the shipped list

```bash
python3 tools/shader/shaderprep.py vtemplate \
  /tmp/nsmbu-shader-tour/record.bin \
  tools/shadercache/courses.nsht
```

`vtemplate` prints the state count and the pipeline count. The new file starts with the bytes `NSHT0001`. It holds hashes, vertex layouts, and pipeline settings. It holds no program bytes.

```bash
python3 -c "print(open('tools/shadercache/courses.nsht','rb').read(8))"
```

Commit `tools/shadercache/courses.nsht`. Leave `record.bin` untracked.

Setup passes `--max 0`. That compiles the recorded states only. A higher `--max` copies a recorded register block onto archive programs that share that block, including programs the tour never drew. Change that bound in `installer/setup.py` only when you want those extra programs in setup.
