# High frame rate camera jitter

Some terrain and some entities jittered when the frame rate was above 60 and the camera moved.
The ground tiles and the character models stayed smooth.
This is the same mismatch that 0.9.0 closed.
The picture used one camera sample for those draws and a different sample for the others.

The design of the in-between camera is in [Frame rate](../developer/framerate.md).
The measured ground steps are in [Measured ground step](../developer/framerate.md#measured-ground-step).
`hook_029C4FE4` leaves the shared sample installed through the game draw.
`hook_024FBF6C` writes the blended pose again after `calcView` and does not restore the logic box there.
The logic box returns after `procDraw_` returns.
An earlier restore put the ground back on the 60 Hz step, because the course layer reads the live ortho.

## The earlier fix

Version 0.9.0 records two fixes.
The ground and the bricks follow the camera between frames.
The ground and the characters share one camera sample.
The picture stays steady when the camera moves.

An earlier 0.8.0 fix stopped Mario from jittering when a logic step ran long.
That fix is the frame pacer.
This note is the camera sample.

Guest logic stays at 60 steps a second.
A higher cap draws extra pictures between those steps.
`present_sample_t` is 1 on a logic picture.
On a hold it is the open fraction of that step.
At 120 fps a hold forces that fraction to 0.5.

`present_camera` writes the shared sample into the view box.
It copies that sample into each model view-projection.
`publish_tile_matrix` writes the same sample into the recorded course-tile matrices.
The tile draw keeps the negated vertical scale.

An early restore put the logic view box back before `ApplicationFramework::procDraw_` at `0x029C4FE4`.
Draws that read the live box then stayed on the logic step.
The course layer is one of those draws.
The ground stepped at 60 Hz while the characters kept the shared sample.

## The draw used to leave the sample open

`hook_029C4FE4` calls `apply_hold_camera` with restore set to false.
`present_camera` used to leave `g_box_open` set through the game draw.
`present_models` bakes poses while that box is installed.
The old hook then ran `f_029C4FE4_orig` and called `finish_open_camera` only after that draw returned.

The in-between box stayed up for `calcView` and for every other draw in `procDraw_`.
`calcView` rebuilt each model from the logic bones.
The port did not write the blended pose again after that call.
The uniform became the in-between camera and the logic-step pose.
The picture jittered.

The hold path in `hook_029C52CC` calls `apply_hold_camera` with restore left at true, before `f_029C5104`.
The picture still goes through `hook_029C4FE4` afterward.
That second call opens the box again for the tile write and the pose bake.

## What the port does

The picture measurements for this order are in [Measured ground step](../developer/framerate.md#measured-ground-step).

`finish_open_camera` runs after `f_029C4FE4_orig` returns.
The shared sample stays installed for the course tiles.
`hook_024FBF6C` runs while that box is open.
The game `calcView` rebuilds model uniforms from the logic bones.
The hook then writes the blended pose again and leaves the box in place.
`finish_open_camera` restores the logic box after the render thread copies the picture.

The grass shift still reads the open box.
`baked_grass_delta` runs before the game draw.

Do not publish the tile matrices after that restore.
`publish_tile_matrix` reads the view box that is installed.
The box at that moment has to be the shared sample.

## Which draws slipped

These draws stay on the shared sample.
Course tiles get `publish_tile_matrix` before the draw when `note_tile_uniform` kept their projection in `g_tile_proj`.
Character models keep that sample when `present_models` baked their uniform.

The ground slipped when the logic box was restored before the draw.
The course layer reads the live ortho at draw time, so that restore stepped the terrain at 60 Hz.
The tile-matrix write does not replace that read.
The view box and the ortho have to be the shared sample together while the course layer draws.

On the next logic picture the fraction is 1.
The slip disappeared.
The slip returned on the next hold.
That alternation was the jitter.

Pipes and enemies that keep a model uniform follow the shared sample.
The frame-rate page says their uniform block stays in memory.
They slip when `procDraw_` runs `calcView` again while the box is open and the hook does not write the blended pose after that call.
`hook_024FBF6C` writes that pose again and leaves the box installed.

Foreground grass is a separate path.
`shift_baked_grass` moves recorded vertices by the gap between the record camera and the open box.
The frame-rate page describes that shift.

## Check

Run `tools/replay/ground_shift.py`.
The script prints the yellow-block deltas from a 120 fps replay of course 1-1.
`class: sample` means about 4 px on each present.
`class: logic-step` means about 8 px.
`class: split` means about 32 px.
This note stays the task until the script prints `class: sample`.
