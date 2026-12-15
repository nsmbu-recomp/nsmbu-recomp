---
name: e2e
description: "Run the graphical installer through shader precompile, then open the game window on the display. Use for a full installer run or a visible game launch."
---

# End to end

A release check follows the Checks heading in the release skill.
This skill is the full first install when that heading is not the one running.
The check is the packaged setup window on the display, through shader precompile, then the game window on that same display.
A package build that never opens the window, a terminal setup, or a hidden boot does not finish this skill.
The setup process and the game stay up until you quit them.
Start each one in the background or under `timeout`.

## Package

In the worktree, `python3 tools/release/host_artifacts.py --no-open` writes `build/installer`.
Done when `build/installer/nsmbu-launcher` exists.

## Installer

Start `build/installer/nsmbu-launcher --setup` on the display in front of the machine.
The setup window stays on that display through shader precompile.
On a new package, continue from Welcome and choose the extracted folder: `game/` plus the name in `game/active`.
When the menu says this release is already prepared, choose Update or Repair so shader precompile runs again.
Done when the setup window shows the shader count and `build/installer/data/setup.log` contains `Shader precompile finished`.
Stop when there is no display. Report that, and leave the hidden path unused.

## Game

On the done screen or the menu, choose Play.
The game window stays on the same display.
The process is the packaged executable under `build/installer`.
Done when that window shows the title or the file select.
Quit the game and the setup window after that picture is on screen.
