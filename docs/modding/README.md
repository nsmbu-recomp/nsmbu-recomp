# Modding

This folder is the modding documentation for NSMBU recomp.

## Live

| Doc | What it covers |
| --- | --- |
| [mod-manager.md](mod-manager.md) | In-game Mods tab, install, storage, shared manifest fields |
| [cemu.md](cemu.md) | `kind: cemu` graphics and shader packs |
| [Guest UI / layout hooks](../../vendor/decomp/docs/ui-system.md#mod-integration) | Pause, `Multi2D`, and native menu hook map (decomp note; C++ hooks today) |

The Mods tab installs Cemu graphics and shader packs only.
Any other package kind is rejected.

## Investigation

| Doc | What it covers |
| --- | --- |
| [intro-skip.md](intro-skip.md) | Native boot path, the `--open` map return, and which confirm button the popup uses |
