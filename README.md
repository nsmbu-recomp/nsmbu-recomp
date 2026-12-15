# New Super Mario Bros. U: Native Port / Recompilation

This project compiles your copy of New Super Mario Bros. U into a native program.
The release includes the runtime, build tools, and installer.

> [!IMPORTANT]
> There is no Nintendo code, no assets, and no game data in this project or its releases.
> You need your own legally dumped copy of the game.
> Nothing in this repo, in any release, or in the build process contains or downloads Nintendo IP.

<a href="https://recomplauncher.com/game/nsmbu-recomp"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

## Features

- Windows, macOS, Linux, Android, and iOS. System notes are under [Install](#install).
- **Up to four players**, each with a controller.
- **[Save states](docs/features/portable-save-states.md)** — <kbd>Shift</kbd>+<kbd>F1</kbd>–<kbd>F5</kbd> saves, <kbd>F1</kbd>–<kbd>F5</kbd> loads.
- **[Mods](docs/modding/README.md)** for Cemu graphics packs and shader packs.
- **[Cheats](docs/features/cheats.md)** — lives, coins, course time, player cheats, and a Yoshi to ride, under Settings → Cheats.
- **[GamePad screen](docs/features/gamepad-screen.md)** in its own window, over the TV picture, or hidden.
- **[On-screen controls](docs/features/on-screen-controls.md)** on Android and iOS.
- **[Screenshots](docs/features/screenshots.md)** of the TV picture — <kbd>F10</kbd> by default.
- **[Sound and language](docs/features/audio.md)** — volume, mute, and console language.
- **[Gyro tilting](docs/features/gyro.md)** with supported controllers, a mouse, the right stick, or the arrow keys.
  Set the source and sensitivity under Settings, then Controls.
  Tilt and recalibrate are rows in the Gyro Emulation group.

Experimental — each has a page under [docs/features](docs/features/):

- **[Higher frame rates](docs/features/frame-rate.md)** — Settings → Graphics.
- **[Wider or taller picture](docs/features/aspect-ratio.md)** — Settings → Display.
- **[Internal resolution and image filters](docs/features/internal-resolution.md)**.

### Controls

These are the defaults.
Change any of them under **Settings → Controls**, where **Reset to defaults** brings these back.

In the game:

| Action | Keyboard | Gamepad |
|---|---|---|
| Move, climb, crouch | <kbd>W</kbd> <kbd>A</kbd> <kbd>S</kbd> <kbd>D</kbd>, or <kbd>1</kbd> <kbd>2</kbd> <kbd>3</kbd> <kbd>4</kbd> for the D-pad | Left stick or D-pad |
| Jump | <kbd>K</kbd> or <kbd>Space</kbd> | <kbd>A</kbd> / Cross (south) |
| Run | <kbd>Left Shift</kbd> | <kbd>X</kbd> / Square (west), or <kbd>Y</kbd> / Triangle (north) |
| Back | <kbd>J</kbd> or <kbd>Esc</kbd> | <kbd>B</kbd> / Circle (east) |
| Spin | <kbd>Q</kbd>, <kbd>E</kbd>, or <kbd>Left Ctrl</kbd> | LB, RB, LT, or RT |
| Tilt (gyro emulation) | Arrow keys | Right stick |
| Pause | <kbd>Enter</kbd> | <kbd>+</kbd> (Start) |
| Bubble, zoom out | — | <kbd>−</kbd> (Select) |

The Back button goes back in menus; in a level it jumps.
The arrow keys aim the gyro-emulated tilt, so the D-pad on the keyboard is <kbd>1</kbd>–<kbd>4</kbd>.

App shortcuts:

| Action | Keyboard | Gamepad |
|---|---|---|
| Settings | <kbd>`</kbd> or <kbd>F12</kbd>; on macOS <kbd>Cmd</kbd>+<kbd>,</kbd> | Home, or click the right stick (<kbd>R3</kbd>) |
| Full screen | <kbd>F11</kbd> or <kbd>Alt</kbd>+<kbd>Enter</kbd>; on macOS <kbd>Cmd</kbd>+<kbd>F</kbd> | — |
| Save states | <kbd>Shift</kbd>+<kbd>F1</kbd>–<kbd>F5</kbd> saves; <kbd>F1</kbd>–<kbd>F5</kbd> loads | — |
| Screenshot | <kbd>F10</kbd> | — |
| Mute | <kbd>M</kbd> | — |
| GamePad screen | <kbd>Ctrl</kbd>+<kbd>G</kbd>; on macOS <kbd>Cmd</kbd>+<kbd>G</kbd> | — |

## Supported versions

USA 1.3.0 is the version this port is written against.
A matching 1.3.0 update is the full support path for a standalone USA or Europe disc.
The USA and Europe base discs alone (title version 0) are playable.
Combo packs are title version 0 and have no separate update folder.

| Region | Title ID | Title version | Status |
|--------|----------|---------------|--------|
| USA | `00050000-10101d00` | 64 (1.3.0) | Supported |
| USA base disc | `00050000-10101d00` | 0 | Supported |
| Europe | `00050000-10101e00` | 80 (1.3.0) | Supported |
| Europe base disc | `00050000-10101e00` | 0 | Supported |
| USA (NSMBU + NSLU) | `00050000-1014b700` | 0 | Supported |
| Europe (NSMBU + NSLU) | `00050000-1014b800` | 0 | Supported |
| Japan | `00050000-10101c00` | — | Not supported yet |

## Install

Download the release for your system from the [Releases](https://github.com/nsmbu-recomp/nsmbu-recomp/releases) page.
Put it in a folder you can write to.
Start the app.
The first start opens the installer.
Each later start launches the game.
Which file to open is the same on every system. What each system requires is below.

### Choose your game

The installer accepts the versions in the table above.
Give it one of these:

1. **Disc image.**
   Use a `.wux`, `.wud`, or raw `.iso` file and its keys.
   A matching 1.3.0 update is optional.
2. **Cemu archive.**
   Use a `.wua` file.
   This option needs no keys.
3. **Extracted folder.**
   Use a folder with `code`, `content`, and `meta`.
   A 1.3.0 update merged into that folder is optional.

The installer asks you to pick that file or folder.

### Keys

Skip this step if you chose a Cemu archive or an extracted folder.

A disc image needs its disc key and the Wii U common key.
Type or paste each key, or point at a key file.
You can also add a matching 1.3.0 update.
A key file can be 16 raw bytes, one line of 32 hex digits, or a Cemu `keys.txt`.
A `.key` file with the same name as the image, or a `common.key` beside it, is picked up automatically. New Super Luigi U is optional: put it in a `dlc/` folder next to the disc image, or choose that folder. A matching 1.3.0 update can sit in an `update/` folder the same way.

### Wait for the build

The installer prepares the game on your computer.
A disc image or a Cemu archive is extracted into the release folder.
An extracted folder stays where it is.
The installer then builds the native game.

The first start takes a few minutes.
When it finishes, start the app again to play.

The release folder is portable. The built game, saves, and settings stay in `data/` inside that folder. Move the whole folder when you want the game in another place.

### Windows

Windows 10 or 11, x86-64, Vulkan. Unzip the release and start `NSMBU.exe`. If SmartScreen blocks it, choose **More info**, then **Run anyway**. Hold Shift while you start the app to open setup again. If the installer window cannot run, use `tools/Setup in a console window.bat`.

### macOS

Apple Silicon, macOS 14 or newer. Unzip the release and open `NSMBU.app`. Keep the app inside that folder. The app is unsigned. On macOS 14, right-click it, choose **Open**, then choose **Open** again. On macOS 15 and newer, open **System Settings → Privacy & Security**, then choose **Open Anyway**. Hold Shift while you start the app to open setup again. If the installer window cannot run, use `tools/Setup in Terminal.command`. Settings → Graphics chooses Metal or Vulkan.

### Linux

x86-64 or arm64, glibc 2.35 or newer, and a Vulkan 1.1 driver. Start `nsmbu-launcher` from the zip, or run the AppImage. If no file window opens, type the path. Run `nsmbu-launcher --setup`, or use the Setup action on `NSMBU.desktop`, to open setup again. If the installer window cannot run, use `tools/setup-in-terminal.sh`.

### Android

Android 13 or newer, 64-bit, Vulkan 1.1. Install `NSMBU-<version>-android-arm64.apk` from Releases. The `android-x86_64` APK is for emulators and Chromebooks. The APK has no game in it. On the device, choose an extracted folder that contains `code`, `content`, and `meta`, a `.wua`, or a disc image with its keys, then tap **Start**. You can leave the app while setup runs. Setup pauses when the device is hot or the battery is low. Tap **Play** when it finishes. Long-press the icon and choose **Game setup** to open the installer again. **Share log** in the setup app sends the logs. An APK that already contains the game is not from this project.

### iOS

iOS 17 or newer. Build the app on a Mac with `runtime/ios/build_ios.sh` after the Mac build has prepared the game. Copy the extracted game into the app's Documents folder as a folder named `game`. The signing profile must allow extended virtual addressing, or the app stops at start.

## Command line

These options belong to the game program.
A release keeps that program in `data/bin/nsmbu` (`nsmbu.exe` on Windows).
On macOS the same program is `NSMBU.app/Contents/MacOS/nsmbu`.
`-h` or `--help` prints this list and exits.

- The game folder (`code`, `content`, `meta`) is `game` under the working folder, or the path in `install.json` after setup.
  `NSMBU_GAME_DIR` overrides it.
- Saves go in `nsmbu/save` under the install data folder, or `NSMBU_SAVE_DIR` when set.
- `--open W-C` opens that course and skips the intro (`1-1`, and so on).
- `--save` picks the save file for that boot (1, 2, or 3).
  With no number it uses save file 1.
  `W-C:2` on `--open` is the same as `--save 2`.
- `--renderer API` chooses `metal` or `vulkan` for this start.
  `--renderer=vulkan` is the same option.
- `--trace` writes each host library call to the log.
- `--warm-shaders` fills the Metal shader cache and then exits.
  With another renderer, the program prints an error and exits.
- `--renderer-smoke` starts Vulkan, runs its smoke test, and then exits.

## More

- [Documentation](docs/README.md)
- [Feature guides](docs/features/)
- [Recomp Launcher](https://recomplauncher.com/game/nsmbu-recomp)
- [How to write an issue](docs/reporting.md)

## Contributing

Build from source, CLI commands, and developer docs are in [CONTRIBUTING.md](CONTRIBUTING.md).

## Notes

This repository was forked from the [Wind Waker HD recompilation](https://github.com/ZeldaWWHDRecomp/ZeldaWWHDRecomp).
The Collision Viewer is based on the collision viewer from [Tsuru](https://github.com/Zenith-Team/Tsuru).
The headers and the decompilation are from [aboood40091/NSMBU-Headers](https://github.com/aboood40091/NSMBU-Headers).

> [!NOTE]
> This project is made with the help of AI agents.
