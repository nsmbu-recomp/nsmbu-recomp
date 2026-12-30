# Frame rate

On the interpolation choices, guest logic stays at 60 steps a second.
Pictures above that rate are extra draws between those steps.
The present cap is 30, 60, 120, 144, 165, or 240, Match display, or a custom cap from 60 to 1000.
**Frame rate delta time** is a separate choice.
It runs one game step per picture at the display refresh rate.
The present-cap variables are in [Interpolation variables](#interpolation-variables).
The sead frame order and the **Frame rate delta time** option are in [Frame rate delta time](../features/frame-rate-delta-time.md).

## In-between pictures

An in-between picture does not run another logic step.
Course models blend their bones between the last two logic poses.
The port also rebuilds each model's view-projection from the camera halfway between those steps and copies that matrix into the model's uniform block.
`RenderObjRenderMgr::calcView` (`0x024FBF6C`) copies the live projection, then rebuilds each model from the logic bones.
The port writes the shared camera into the model uniforms and the recorded course-tile matrices before `procDraw_`.
It restores the logic view box, and `procDraw_` draws with that box.
The course tiles use the matrices written before the draw.

The blend weight is 1 on the logic picture and the open fraction of the 60 Hz step on a hold.
Both the bone blend and the model camera use that same weight.

## Measured ground step

Once course 1-1 is scrolling steadily, the logic view box advances 3 world units per step.
A 120 fps hold draws the camera 1.50 units behind that box.
At 1280×720 that half step is about 4 px on the ground.

The opening of 1-1 locks the camera.
The first scroll is a catch-up, and the ground moves much faster there.
`nsmbu-agent py -s ground checks/ground_shift.py` captures six frames when player x passes 1500, which is that catch-up.
A large yellow-block delta from that script is the unlock, not the steady half step.
The pad timeline is `tools/scripting/replays/course_1_1.py`.

## Course tiles

Course tiles do not use the model uniform block.
The course-layer draws read the live ortho at `RenderInfo+0x18`.
Top, bottom, left, and right are the floats at `0x9C`, `0xA0`, `0xA4`, and `0xA8`.
The ground and brick passes are in that layer, not only `0x0269325C`.
`sead::OrthoProjection::setTBLR` (`0x02A06818`) stores those floats.
`Renderer::calcForAreaTask` (`0x024FA76C`) fills that ortho from the renderer view box at `Renderer+0x10` (`min x`, `min y`, `max x`, `max y`).
The call is `setTBLR(-min y, -max y, min x, max x)`.
Wide aspect is applied in that `setTBLR` hook, so the tile edges have to go through the same hook as the model projection.

The port writes the shared sample into the recorded tile matrices before this read.
The draw then uses those matrices with the logic view box restored.

## The course draw uses the patched matrices

`hook_029C4FE4` opens the shared sample, writes the tile matrices and the model uniforms, then restores the logic view box.
`procDraw_` runs with that logic box.
`calcView` during that draw rebuilds model uniforms from the logic bones.
`hook_024FBF6C` writes the shared sample into those uniforms and restores the logic box again.
A shared-sample box left installed through `procDraw_` makes the ground jump with the camera unlock on each present.

`calcForAreaTask` stores the projection on the 3D layer at `+0x48`.
The TV slot is layer 9 and the GamePad slot is layer `0x17`.
Calling it when either pointer is null writes guest address `0x48` and the process crashes.
The port skips that call while either slot is missing.
That happens on a pipe or a level exit, when the box is applied outside the game's own camera update.

## What the port does

The picture measurements for this order are in [Measured ground step](#measured-ground-step).

`present_camera` copies the shared sample into the model view-projection.
`publish_tile_matrix` copies that sample into the recorded course-tile matrices.
`LayerMgr::calcDL` records their projection into the display list with `GX2SetVertexUniformReg`.
A later present repeats that list.
The site at `0x0269110C` runs after the function has stored the uniform location in `r31`.
The matrix for the following store is the course camera.
The port points the capture at `Renderer` plus the projection offset.
The kept slots use the world-camera scale, about 0.005.
The tile draw negates the vertical scale.
The port writes the shared sample into those words and keeps that sign.
A later upload of the logic-step matrix is slid onto the shared sample before it is stored.
An upload while the shared sample box is already installed is left as it is.
The individual course-layer draw functions are not hooked.
The model pose is baked while that camera is still installed.
`hook_029C4FE4` restores the logic view box before `procDraw_`.
The port calls `publish_tile_matrix` while the shared sample box is still installed.
The port waits for the render thread to copy that picture before it writes those uniforms again.
Pipes and enemies already follow that matrix because their uniform block stays in memory.
The tile matrix does not.

## Grass

The foreground grass is a `TexQuadDeco` quad.
`0x0268B67C` calls `updateGrassAndFlowers` (`0x02686428`) on the 60 Hz step.
That call writes each bush position at `+0x44` and a width pair at `+0x54`.
Kind 3 also uses an offset vector at `+0x4C`.
The draw at `0x02501D08` builds quads from those arrays in world space.
It uses the wave heap for edge width and scale (`f29` and the float at `+4` in each eight-byte pair), vec3 positions at `+0x44`, and per-quad sway at `TexQuadDeco+0x570`.
The `Bg+0x38D4` / `+0x38D8` / `+0x38DC` tables only supply instance pointers and tags; do not blend them.
`0x0268B70C` runs while the logic step records the picture.
A hold step does not call it.
That step's `procDraw_` repeats the recorded vertices.
The port adds the gap between the record camera and the in-between camera to every baked vertex X and Y in the recorded half of the vertex buffer.
Each vertex is 0x88 bytes, and the position is the first three floats.
The half is selected by the word at `+0x394` on the draw object (`*(parent+0x24)` of `*0x101D2DB0`).
It puts the original bits back after the render thread copies the picture.
The side list at `+0x30` is left alone.
When `+0xD28` is zero that list is one vec3, and writing the quad count past it clears the next object's header.
`NSMBU_INTERP_GRASS_TRACE` counts `[interp] grass px` lines after the course camera moves 4 units.
`scr` is that quad in TV pixels under the view box at record time.
`slip` is how many pixels the quad moved relative to that camera since the previous line.
`hold=0` on every line means the samples are logic pictures only.

## Interpolation variables

`NSMBU_INTERP_FPS` is the present cap.
The listed rates are 30, 60, 120, 144, 165, and 240.
Any other value from 60 to 1000 is a custom cap.
A value below 60, other than 30, is treated as 60.
The 30 fps preset runs two logic steps per picture.

`NSMBU_UNCAPPED=1` starts in Fast forward.
That mode runs one game step per picture and sets no frame limit.
`NSMBU_INTERP=0` forces in-between pictures off for that start.
`NSMBU_INTERP=1` forces them on.
When `NSMBU_INTERP` is unset, in-between pictures above 60 fps stay on.
Off keeps one picture per game step and paces those pictures at 60 fps.
The 30 fps preset still runs two logic steps per picture.
`NSMBU_TRUE_FPS=1` starts **Frame rate delta time**.
That start ignores a saved interpolation cap.
Other interpolation names, including `NSMBU_INTERP_PACED`, stay in `runtime/src/core/env.h` until a feature page describes them.
How a Debug choice is saved is in [env.md](env.md).

## Pose checks

A picture's pose is the uniform block copied when its display list runs.
Copy that block at submit.
`vendor/ZeldaWWHDRecomp/runtime/src/gx2/submitted_uniforms.h` is that copy.
`interp_picture_test` checks that a later write to the live block leaves the copied pose unchanged.
A pose or camera change is done when that test passes and two consecutive TV frames are dumped with `NSMBU_DUMP_FRAMES`.
`NSMBU_INTERP_MODEL_TRACE` is how many moving course pictures to log.
Each `[interp] pose` line has the hold flag, the blend weight, and the previous, current, and drawn bone translations.
The `pose-direction-120` playtest walks in `1-1` at 120 fps.
It checks that the drawn point stays on the segment between the two logic poses.
Each player's head is a one-bone model with no skeleton uniform.
That playtest also checks the uploaded shape matrix.
A hold does not run `calcGPU`, so the uniform would otherwise keep the full camera step.
The dump steps are in [automation.md](automation.md).
