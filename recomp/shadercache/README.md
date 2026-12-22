# Shader course list

`courses.nsht` is the draw list setup compiles before the first course.
The file in this directory is the worlds 1 through 9 course list, taken on USA 1.3.0.
It includes the entrance recording and later-room draws from noclip fly-throughs.
It has 2,140 shader states and 1,932 pipelines.
`vtemplate` prints those two counts.

The file starts with the eight bytes `NSHT0001`.
The rest is a zlib stream, version 1.
Each state has a 64-bit FNV-1a hash of the program, a vertex or pixel mark, a link to the vertex state when the state is a pixel shader, the vertex attributes, and GPU register pairs.
Each pipeline names two states by index and stores the topology, the color targets, the depth target, and more register pairs.
Register addresses `0xA210`, `0xA216`, and `0xA225` are omitted.
Those three registers hold program pointers.

The hash, the layouts, and the register values were measured from a run of the game.
The file has no shader program, no SPIR-V, and no driver cache.
The recording that still has the program bytes stays outside the repo.
`record.bin` is that recording.
`headstart.bin` is the local file setup writes after it matches the hashes to the player's dump, and `headstart.bin` is gitignored.

Setup reads this file with `recomp/shader/shaderprep.py vbuild` and `--max 0`.
That compiles the recorded states only.
A room those visits did not draw, a world from 11 through 18, and a Luigi U pack that exists only under `RDashRes` can still compile on first use.

Replace the file with [Refresh the shader course list](../../docs/developer/shader-tour.md).
