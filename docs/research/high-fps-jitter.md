# High frame rate camera jitter

Some terrain and some entities jittered when the frame rate was above 60 and the camera moved.
The ground tiles and the character models stayed smooth.
The picture used one camera sample for those draws and a different sample for the others.
The port now writes one sample into both, then restores the logic view box before the game draw.

The design of the in-between camera is in [Frame rate](../developer/framerate.md).
The measured camera step is in [Measured ground step](../developer/framerate.md#measured-ground-step).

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

## The capture pointed at the shader

`LayerMgr::calcDL` records the tile projection on the logic step.
The upload site `0x0269110C` sits after the function stores the uniform location in `r31`.
An earlier capture read `r31`, so it kept the shader object.
Those slots were a scale-2 ortho.
The world-camera scale is about 0.005.
`publish_tile_matrix` then wrote the shared sample into the wrong words, and the ground stayed on the recorded logic step.

The port points the capture at the renderer projection.
The kept slots are the course camera.
The tile draw negates the vertical scale, and the write keeps that sign.

## The draw restores the logic box

`hook_029C4FE4` opens the shared sample and writes the tile matrices and the model uniforms.
`finish_open_camera` then restores the logic box, and `procDraw_` runs after that restore.
`hook_024FBF6C` writes the blended pose after `calcView`.
On that path it restores the logic box too.

An earlier build left the shared sample box installed through `procDraw_`.
On the 1-1 camera unlock the ground jumped by the full catch-up on every present.
The matrices are already patched, so the draw does not need that box.

The grass shift still reads the open box.
`baked_grass_delta` runs before the restore.

Do not publish the tile matrices after that restore.
`publish_tile_matrix` reads the view box that is installed.
The box at that moment has to be the shared sample.

## Which draws share the sample

Course tiles draw the matrices in `g_tile_proj`.
Character models keep the sample that `present_models` baked into their uniform.
A later upload of the logic-step matrix, while the logic box is restored, is slid onto that sample.
An upload while the shared sample box is already installed is left as it is.

Pipes and enemies that keep a model uniform follow the shared sample.
Foreground grass is a separate path.
`shift_baked_grass` moves recorded vertices by the gap between the record camera and the open box.
The frame-rate page describes that shift.

## Check

Play course 1-1 at 120 fps with `tools/replay/1-1.replay` until the camera is following, past the opening lock.
The ground and the characters move together.
The opening scroll is a catch-up.
`tools/replay/ground_shift.py` captures that opening scroll.
