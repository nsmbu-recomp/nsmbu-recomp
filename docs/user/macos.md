# macOS

NSMBU on macOS ships as `NSMBU.app` on Apple Silicon (macOS 14 or newer).

The default build includes Metal and Vulkan (MoltenVK).

Pick the renderer in Settings → Graphics, or set `NSMBU_RENDERER`.

## Release install

Download the macOS zip from [GitHub Releases](https://github.com/nsmbu-recomp/nsmbu-recomp/releases).

Unzip into a writable folder and open `NSMBU.app`.

The first start opens the installer.
Each later start launches the game.

The installer uses the system file chooser.
You can also drag a file into the window and press Enter.

The app is unsigned.
On macOS 14, right-click `NSMBU.app`, choose **Open**, then choose **Open** again.
On macOS 15 and newer, open **System Settings → Privacy & Security**, then choose **Open Anyway**.

Hold Shift while you start **NSMBU** to repair the install, update the game, or choose a different file.

The release folder is portable.
Keep `NSMBU.app` inside the unzipped folder.
The built game, game files, saves, and settings stay in `data/` inside that folder.
Move the whole folder when you want the game in another place.
Logs for bug reports are in [logs.md](logs.md).

Skip keys if you chose a Cemu archive or an extracted folder.
A disc image needs the disc key and the Wii U common key.
The disc key belongs to that image.
The common key is the same on every Wii U.
On the Keys screen, type or paste each key's 32 hex digits into its own field.
The text field hides the key.
Keys stay in memory until extraction starts.
The setup log never stores keys.
Put a matching 1.3.0 update in an `update/` folder next to the disc image (`code/`, `content/`, `meta/`), or choose that folder in the installer.
New Super Luigi U is optional.
Put that add-on in a `dlc/` folder next to the disc image, or choose the folder there.
The folder can be the decrypted title (`code/`, `content/0010/`, `meta/`), a Cemu title folder, or `content/0010` by itself.
A Cemu archive that already contains the matching add-on installs it with the game.
Key files are optional.
If a `.key` file with the same name as the image sits next to the image, the installer uses it.
If `common.key` sits next to the image, the installer uses that too.
You can also choose a key file.
A key file can be 16 raw bytes, one line of 32 hex digits, or a Cemu `keys.txt`.

If the installer window cannot run, use `tools/Setup in Terminal.command`.
It asks the same questions.

## Build from source

Set up the game on this Mac ([game/README.md](../../game/README.md)), then:

```bash
nsmbu game usa-1.3.0 --recomp
nsmbu build
nsmbu run
```

Architecture and recompilation overview: [how-it-works.md](../developer/how-it-works.md).

MoltenVK behaviour, menus, and macOS-specific Vulkan defaults: [vulkan.md](../developer/vulkan.md).

## iOS from this Mac

The iPhone and iPad app is built on the same machine after `build/gen` exists.

See [ios.md](ios.md).

## Related

- [linux.md](linux.md) — Vulkan/SDL desktop
- [android.md](android.md) — Android APK
