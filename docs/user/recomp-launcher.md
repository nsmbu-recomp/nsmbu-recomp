# Recomp Launcher

[Recomp Launcher](https://recomplauncher.com/game/nsmbu-recomp) sets this port up from your own copy of the game and starts it.
Every release includes the description the launcher reads, so you do not configure the setup yourself.

The copy stays yours.
This project never downloads the game.

## What you give it

Give the launcher one of these:

- A Cemu archive (`.wua`). This needs no keys.
- A disc image (`.wud`, `.wux`, or a raw `.iso`). This needs the Wii U common key and that disc's key.
  A `.key` file named like the image, next to the image, is used when you do not pick a key file.
  A key file can be 16 raw bytes, one line of 32 hex digits, or a Cemu `keys.txt`.
- The extracted game folder, the one that contains `code`, `content`, and `meta`. That folder stays where it is.

A raw `.iso` or `.wud` that is the size of a known disc must be one of those copies.
The launcher names the file when it is not.

Two more folders are optional:

- The 1.3.0 update, when your copy is the base disc or the base folder. Skip it when the copy is already 1.3.0.
- New Super Luigi U, if you have it. Give the add-on folder (`content/0010`), not the game folder.

## Setup and play

The first Play runs setup once, with no setup window.
Setup extracts a disc or an archive, builds the game, and can take a few minutes.
The screen shows that progress.
Before setup, you can turn on Skip shader precompile.
The launcher setup screen has no Skip button.
The game then compiles a shader the first time a scene needs it.
When `data/install.json` is in the install folder, setup is done.
The next Play starts the game.

An update of the port runs setup again so the game is built for that release.
To open the setup window yourself, start the app outside the launcher.
On Windows and macOS, hold Shift while it starts.
On Linux, run `nsmbu-launcher --setup`.

Windows 10 or newer, Linux with glibc 2.35 or newer, and macOS 14 or newer can run it.
Windows and Linux need Vulkan 1.1.

## Settings

The game's page has the picture, frame rate, and sound settings.
They are the same choices as in the game: window or fullscreen, resolution, aspect ratio, 60 fps, 120 fps, or uncapped, v-sync, FXAA, texture filtering, the GamePad screen, language, volume, and mute.
The page writes `data/nsmbu/settings.ini`.
A change you make in the game is the same file.

The launcher's picture packs do not apply.
This port draws with its own Vulkan or Metal renderer.

## Saves, logs, and mods

The page can open your saves and the logs from the last run.
Clear shader cache only when the picture looks wrong after an update.
That removes shaders the game has already built. The next start builds them again.

A mod you turn on in the launcher is on when the game starts.
Saves are in `data/nsmbu/save`.
Logs are in `data/nsmbu/logs`.
