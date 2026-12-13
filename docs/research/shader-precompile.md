# Shader compile before the first course

A hitch on a new course is the host compile of a GPU program the boot scene never drew. The disc already holds the program. Setup compiles the recorded course entrances for worlds 1 through 9 before you play. That compile is the head start. A room the entrance did not draw can still compile on the first draw.

On an Intel Arc B580, the 1-1 head start cut the long course swap from 1178.6 ms to 340.7 ms. Pipeline creates on that GPU stayed under 5 ms. Translation was the long wait. The dumps on this machine supplied the archive counts on 2026-12-13.

## Two compiles cause the hitch

Each new draw can stop the frame twice.

Translation is the first stop. The renderer reads Latte microcode and register values, and Cemu's decompiler writes SPIR-V or MSL. `runtime/src/gfx/vulkan/shaders.cpp` does that work for Vulkan. The translated SPIR-V can go into `shadercache/vulkan-shaders/spirv.bin`. The next start on the same port build skips that translation.

The driver pipeline is the second stop. `vkCreateGraphicsPipelines` builds one pipeline for one full draw state. That state is the two shaders, the vertex fetch, the blend, the depth test, and the target formats. The driver cache is local to the GPU and the driver. A new driver drops the cache. The SPIR-V file stays valid, and the pipeline compile runs again.

On the Wind Waker ports, the pipeline compile is the long hitch. A complete SPIR-V file does not remove that hitch. On this Arc B580, translation was the long hitch. [The 1-1 head start cut the long swap](#the-1-1-head-start-cut-the-long-swap) has the times.

## Setup compiles the boot scene and the recorded courses

Setup calls `precompile_shaders` in `installer/setup.py` after the game is built. `build_course_headstart` runs first. The function resolves `tools/shadercache/courses.nsht` against the player's dump and writes `shadercache/headstart.bin` in the data directory. The command is `tools/shader/shaderprep.py vbuild` with `--max 0`.

`courses.nsht` is an `NSHT0001` template. The template holds hashes, fetch attributes, and register pairs. The template has no program bytes, so a release can ship `courses.nsht`. `headstart.bin` holds the program bytes, so `headstart.bin` stays on the player's computer. `NSMBU_SHADER_TEMPLATE=0` skips the template. A path in `NSMBU_SHADER_TEMPLATE` replaces `courses.nsht`. If `vbuild` fails, setup still warms the boot scene, and the course shaders compile on the first draw.

`run_shader_warm` then starts the game with `NSMBU_SHADER_WARM` and `NSMBU_HEADSTART`. The windows are hidden. Audio is off. Host input is off. `replay_shader_headstart` in `runtime/src/gfx/vulkan/shader_capture.cpp` runs only while that warm is active. `replay_shader_headstart` translates the head start and creates the pipelines. The warm then draws the title and the file-select scene. The warm does not open a course.

`decide_shader_warm` in `runtime/src/gfx/shader_warm.h` locks the shader count after 1.5 seconds with no new shader. That limit is `kShaderWarmDiscoverMs`. The warm then compiles the locked set. A stop file, or the 15 minute cap, ends the warm at once. An empty run ends after 90 seconds. After the count locks, a compile that stays stalled for 60 seconds ends the warm. When the last shader is ready, the game draws for 2 more seconds so the caches can save, and then the warm ends.

On this machine the locked boot count was 15 shaders in one install and 23 in another. Both runs drew the title and the file-select scene. The recorded course shaders in that same warm come from the head start.

Setup passes `--max 0`. Setup does not copy a recorded register block onto a program the template never drew. A higher `--max` copies that block onto a program the template never drew. The extra records can cover a skipped course, and the extra records can also compile a variation the game never draws.

**Settings → Graphics → Shader compile** is the miss path, in `runtime/src/gfx/background_shaders.h`. **Off** is the default. The frame waits, and Vulkan shows the last complete picture again. **Fast** sets `NSMBU_BG_SHADERS` to `fast`. The frame gets 4 ms, from `NSMBU_BG_SHADER_WAIT_MS`, and then Fast leaves that draw out of the frame until the pipeline is ready. A target the CPU reads back still waits.

After a driver update, the SPIR-V file can stay. **Recompile shaders** builds the pipelines again.

Metal keeps a different cache. It records every translated shader and pipeline in `~/Library/Caches/nsmbu/shaders.bin`, and a later launch replays that file. [How this port works](../developer/how-it-works.md) describes the Metal cache. Vulkan replays `headstart.bin` during the warm, and the translated shaders stay in `spirv.bin`.

## The archives store programs

USA 1.3.0 `content` holds 37,628 SHARCFB entries in 781 archives. Those entries are 2,680 distinct vertex and pixel programs. The identity is the stage plus the microcode. The same microcode in many course packs counts once.

Two archives hold most of the unique programs:

| File | Entries | Distinct programs |
| --- | --- | --- |
| `content/CAFE/agl_resource_cafe.sarc` | 3,126 | 1,452 |
| `content/Common/shader/shaderfb.szs` | 2,146 | 604 |

`shaderfb.szs` is Yaz0. The named archives inside `shaderfb.szs` are nw4f shader packs. The largest is `nw4f_cs_shader.sharcfb`, with 1,782 entries. `shaderfb.szs` also has `nw4f_dv_shader.sharcfb`, plus packs for water, Koopa, clouds, the background, Mii, the light mask, and the mosaic. In `shaderfb.szs` the entries are 1,073 vertex programs and 1,073 pixel programs, and 604 distinct pairs of stage and microcode.

`agl_resource_cafe.sarc` is the AGL technique archive. `agl_technique.sharcfb` alone has 2,866 entries in the tree. Course packs repeat the same programs. `content/Common/actor/jyotyuActorPack.szs` has 510 entries and 66 distinct programs. `content/Common/course_res_pack/1-2.szs` has 300 entries and 42 distinct programs.

Four Cafe files use the `Gfx2` format. The SHARCFB count leaves them out.

| File | Size |
| --- | --- |
| `content/CAFE/lyt_BuildinShader.gsh` | 202,384 bytes |
| `content/CAFE/font_BuildinShader.gsh` | 6,664 bytes |
| `content/CAFE/FFLShader.gsh` | 5,144 bytes |
| `content/CAFE/primitive_renderer_cafe.gsh` | 2,196 bytes |

The four `.gsh` files are the layout shaders, the font shaders, the Mii face shaders, and the primitive renderer.

`shaderfb.szs`, `agl_resource_cafe.sarc`, and those four `.gsh` files are byte-identical on `game/usa-1.0.0`, `game/usa-1.3.0`, `game/eu-1.0.0`, and `game/eu-1.3.0`. The SHA-256 prefixes, in that file order, are `9a15eac5042b`, `3fc333f9d172`, `e04078341f99`, `b43c0eef8c1b`, `c13364c9c649`, and `27c12959a068`. Course packs were not in that hash, so a course pack can still differ by version.

The Luigi U tree `game/usa-1.3.0-dlc/content/0010/course_res_pack` has 10,170 entries in 134 archives and 247 distinct programs of its own. This count does not include the overlap with the 2,680 base programs, so the combo is between 2,680 and 2,927 programs.

The count used `walk` and `sharcfb_shaders` from `vendor/ZeldaWWHDRecomp/tools/shaderprep.py`. A blob counts when the magic is `BAHS`, the version is 8 or 9, and the size field equals the blob length. The name must be at most 256 bytes. The distinct key is the SHA-1 of the stage byte plus the microcode. `sharcfb_shaders` yields a vertex program or a pixel program. The 2,680 count leaves out a geometry shader. The count also does not prove that the bytes at draw time match the archive. [The 1-1 head start cut the long swap](#the-1-1-head-start-cut-the-long-swap) compares the live programs with the archives.

A scan of these archives cannot list the pipelines. The game chooses the blend, the depth test, the target formats, and the vertex fetch when it draws. Many AGL variations may never draw. Translating all 2,680 programs would still miss the draw state that `vkCreateGraphicsPipelines` needs. That call is the compile that removes the hitch, for states the game uses.

A partial Cemu cache of this game had 886 pipelines and 149 shaders, about six pipelines for each shader. If every one of the 2,680 programs were used at that ratio, the set would be on the order of 16,000 pipelines. That estimate is still smaller than Wind Waker's 40,000 recorded pipelines. The boot warm of 15 to 23 shaders does not cover that estimate. Setup compiles the states in the shipped recording. The 1-1 measurement shows the swap that remained for that smaller list.

## Wind Waker records state, then compiles on the player GPU

`vendor/ZeldaWWHDRecomp/tools/shaderprep.py` is the tool. The notes for maintainers are `vendor/ZeldaWWHDRecomp/tools/shadercache/README.md`.

Wind Waker HD stores compiled GX2 programs in SHARCFB archives. The magic is `BAHS`. The tool walks Yaz0 and SARC containers under the dump and reads each vertex program and each pixel program. The note at the top of the tool counts about 30,000 distinct shaders. It also says that 95 percent of the programs from boot to Outset Island are in those archives.

The archive does not store the draw state. Wind Waker picks the blend, the depth test, the target formats, the texture formats, and the vertex fetch when it draws.

The Wind Waker port records that state while someone plays. Export writes `my-template.bin`. The schema is `WWHT0003` in `tools/shaderprep_format.py`. A record holds a program hash, the stage, register pairs, semantic fetch attributes, and typed pipeline settings. The file has no microcode, no fetch instructions, no SPIR-V, and no driver blob. A release can ship that file.

The private repository `ZeldaWWHDRecomp/shader-template` holds the release template. `template.ref` pins the commit and the SHA-256. Players send exports to Wind Waker issue 177. Maintainers merge the exports, then distill. Distill keeps one state for each distinct translated shader. The private repo keeps the full template as `template-full.bin`. A full-game template is about 90,000 states and 40,000 pipelines, about 8 MB on disk. The decoded JSON is about 300 MB.

Setup resolves each hash against the player's archives and writes a local head start. The head start contains program bytes, so the head start stays on the player's computer. From a full template, setup builds a head start of about 120,000 records and about 90 MB.

`--max 0` writes only states the template recorded. A higher limit copies a recorded register block onto an unseen program that shares that block. That copy is the family guess, and the copy is speculative. Wind Waker setup uses `--max 0`.

The Wind Waker port then translates the head start and calls the driver. On a Mac with Xcode 26 or newer, `tools/installer/shader_library.py` also builds `shaders.metallib`. Play does not compile a Metal shader from source. Vulkan has no portable library of that kind. The driver compile stays on the player's computer.

A scene the template never recorded can still hitch once. The renderer waits for the exact state and can repeat the last complete picture. An ordinary launch skips the preparation. A driver change, or a rebuild request, runs setup again.

Twilight Princess HD is the same runtime. Its head start reads `content/Shaders.pack.gz` plus a local template. Super Mario 3D World recomp is a fork of the same tree. Its README lists a pipeline cache and a pre-translated shader pack. Its Vulkan notes say that a cold shader can stall, and that the template covers recorded states only.

## Other ports compile recorded state on the player GPU

These projects do not share one file format. Each one stores a list of draw state that can move between computers, then compiles that list on the player GPU.

| Project | What setup or the load screen builds | What can still hitch |
| --- | --- | --- |
| Wind Waker, Twilight Princess HD, Super Mario 3D World | Pipelines for every recorded state, from the player's archives. A Mac with Xcode 26 can also build `shaders.metallib`. | A scene the template never recorded. The driver compile after a driver update, until setup runs again. |
| SwitchWakerHD | About 23,000 console shaders from the same sealed template, opened with the player's dump. | A program the saved record and the family guess both missed. |
| Monado (Xenoblade Chronicles DE) | A seed of about 30,000 pipeline variants, then a warm of each area at its load screen. The SPIR-V pack is `cache/spirv.pack`. | The first visit to an area after a driver update. |
| Mario Kart 8, native recomp | A local recipe seed, `NX_PIPELINE_RECIPE_SEED`, merged into the run catalog. | A pipeline the seed does not contain. New pipelines still compiled later during play. |
| Cemu | A shader cache that other players can reuse, plus a file of GPU state. The load screen rebuilds pipelines from that state on many threads. | A shader the cache never saw. Cemu learns a shader only after the game draws it. |
| Breath of the Wild, Android recomp | A learned list of pipelines, built one at a time off the UI thread. A load screen uses a worker pool. | The first use of a pipeline that is not on the list yet. |

SwitchWakerHD measured a full-game manifest of 164,243 variants and 8,432 distinct programs. Distill reduced that to one state per translated shader. An early title-screen sample looked patched. A later search of every archive found 354 of 367 programs byte for byte. That search did not find the other 13 programs. The shipped plan uses the sealed template.

The Mario Kart 8 recipe seed is a local file from an earlier capture. On Sweet Sweet Canyon the peak interval was 3.0 to 3.4 seconds before the seed, and 417 ms with the seed. On Thwomp Ruins the peak was 2.7 to 3.3 seconds before the seed, and 319 ms with the seed. Eleven later pipelines in that run still cost 291 ms.

Cemu 1.25 split the caches. `_shaders.bin` holds the translated shader identity and can move between machines. `_vkpipeline.bin` holds the GPU state at the moment Cemu created the pipeline. The driver blob itself does not move. Pipeline files from one region do not match another region. Shader files can match, after a rename to the title id.

Async compile lets the frame continue. The draw appears when the shader is ready.

A public Cemu cache for New Super Mario Bros. U plus New Super Luigi U lists 149 shaders and 886 pipelines. That cache is one partial play. It is smaller than the set of programs on the disc. A full Super Mario 3D World cache on the same site is about 4,000 shaders and about 7,000 to 8,000 pipelines.

## The 1-1 head start cut the long swap

The check ran on 2026-12-13. The host was Linux. The GPU was an Intel Arc B580. The Vulkan driver was 26.3.2. The binary was the debug build. The live compare used the USA 1.3.0 dump only. The shared shader archives on the Europe dumps match the USA 1.3.0 archives. The check did not start the Europe dumps.

Both runs opened course 1-1. The cold run started with an empty SPIR-V cache and an empty pipeline cache. The second run used the caches that the head start filled. These times used one visit to 1-1, from boot through the course. The shipped template is now the entrance list for worlds 1 through 9: 1017 shader states and 834 pipelines. A room past an entrance can still compile on first use. Worlds 11 through 18 were not opened.

The recording has 73 shader states and 58 pipelines. Those states are 62 distinct programs. 44 of the 62 programs match an archive program byte for byte. The other 18 do not: 8 vertex programs and 10 pixel programs. `courses.nsht` has no program bytes. The local head start resolved 53 states and left 20 empty. Replay compiled 53 shaders and 36 pipelines in 1093 ms. Replay skipped 22 pipelines because a shader was missing.

On this GPU the long wait was SPIR-V translation. Driver pipeline creates stayed under 5 ms. The course hitch was the slow swap where the compile count left the boot shaders.

| | Cold caches | After the head start |
| --- | --- | --- |
| Longest course swap | 1178.6 ms (swap 412) | 340.7 ms (swap 411) |
| SPIR-V compiles in that report | 68 in 1612.5 ms, 0 disk hits | 16 in 440.2 ms, 52 disk hits |
| Pipeline creates in that report | 52 in 4.2 ms | 52 in 2.0 ms |
| End of the run | 73 SPIR-V compiles, 1845.4 ms | 18 SPIR-V compiles, 552.7 ms, 55 disk hits |

The 18 programs that are not in the archives wait on the first draw. That wait is the 340.7 ms swap on the 1-1 list. A draw the shipped list does not record can still wait once. After a driver update, the SPIR-V file can stay, and **Recompile shaders** builds the pipelines again. Setup passes `--max 0`, so setup does not add programs the recording never drew.

Refresh the shipped list with [Refresh the shader course list](../developer/shader-tour.md).
