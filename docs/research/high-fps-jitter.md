# High frame rate camera jitter

Some terrain and some entities jitter when the frame rate is above 60 and the camera moves.
The ground tiles and the character models stay smooth.
This is the same mismatch that 0.9.0 closed.
The picture uses one camera sample for those draws and a different sample for the others.

The design of the in-between camera is in [Frame rate](../developer/framerate.md).
This note is why that design is not what the draw hook does now.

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

The port restores the logic view box before `ApplicationFramework::procDraw_` at `0x029C4FE4`.
Draws that read the live box stay on the logic step.
That step matches the positions those draws already computed.
The baked matrices keep the shared sample.
The ground and the characters then move together.

## The draw leaves the sample open

`hook_029C4FE4` calls `apply_hold_camera` with restore set to false.
`present_camera` leaves `g_box_open` set.
The in-between box stays installed.
`present_models` bakes poses while that box is installed.
`f_029C4FE4_orig` then runs the whole draw.
`finish_open_camera` restores the logic box only after that draw returns.

That is the order the frame-rate page says not to use.
The in-between box stays up for `calcView` and for every other draw in `procDraw_`.
Those draws use positions from the logic step.
The camera sample is the hold fraction.
The two samples differ while the camera moves.
The picture jitters.

`hook_024FBF6C` returns when `g_box_open` is set.
The game `calcView` copies the open box before that return.
The port does not write a fresh shared sample for that model.
The port does not restore the logic box.
A model that `present_models` already baked can be overwritten here.
The new uniform is the in-between camera and the logic-step pose.

The hold path in `hook_029C52CC` calls `apply_hold_camera` with restore left at true, before `f_029C5104`.
The picture still goes through `hook_029C4FE4` afterward.
That second call opens the box again and leaves it open for the draw.

## Which draws jitter

These draws stay on the shared sample.
Course tiles get `publish_tile_matrix` before the draw when `note_tile_uniform` kept their projection in `g_tile_proj`.
Character models keep that sample when `present_models` baked their uniform.

These draws jitter.
A course-layer draw repeats the logic-step projection from its display list when `g_tile_proj` does not keep that matrix.
An entity or a terrain batch that reads `Renderer+0x10` during `procDraw_` uses the open in-between box.
The logic step computed those positions.

On the next logic picture the fraction is 1.
The slip disappears.
The slip returns on the next hold.
That alternation is the jitter.

Pipes and enemies that keep a model uniform follow the shared sample.
The frame-rate page says their uniform block stays in memory.
They jitter when `procDraw_` runs `calcView` again while the box is open.
That call replaces the uniform block.

Foreground grass is a separate path.
`shift_baked_grass` moves recorded vertices by the gap between the record camera and the open box.
The frame-rate page describes that shift.

## What to change

After the tile write and the pose bake, restore the logic box.
Do that before `f_029C4FE4_orig`.
Leave `g_box_open` clear for the game draw.
`hook_024FBF6C` can then write the shared sample for each model.
That hook restores the logic box after the write.
Draws that only read the live box stay on the logic step with their positions.

Do not publish the tile matrices after that restore.
`publish_tile_matrix` reads the view box that is installed.
The box at that moment has to be the shared sample.

Check the picture with the camera moving in a course at 120 fps and at a cap above 120.
The ground, the bricks, the characters, and the other terrain keep one screen position through a hold and the next logic picture.
`NSMBU_INTERP_CAM_TRACE` logs the drawn box.
A hold line shows the blended box.
A logic line shows the current step.
