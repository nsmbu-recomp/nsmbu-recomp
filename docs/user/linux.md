# Linux

NSMBU on Linux uses the Vulkan renderer through SDL3.

## Release install

Download the Linux zip or AppImage from [GitHub Releases](https://github.com/nsmbu-recomp/nsmbu-recomp/releases).

x86-64 and arm64 builds need glibc 2.35 or newer and a Vulkan 1.1 driver.

Start `nsmbu-launcher` from the zip, or run the AppImage.

The first start opens the installer.
Each later start launches the game.

The installer uses Zenity or KDialog when one of those programs is installed.
If no file window opens, type the path.
You can also drag a file into the window and press Enter.

Run `nsmbu-launcher --setup`, or use the Setup action on `NSMBU.desktop`, to repair the install, update the game, or choose a different file.

The release folder is portable.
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

If the installer window cannot run, use `tools/setup-in-terminal.sh`.
It asks the same questions.

## Build from source

Set up the game on this machine ([game/README.md](../../game/README.md)), then use the `nsmbu` CLI ([cli.md](../developer/cli.md)):

```bash
nsmbu game usa-1.3.0 --recomp
nsmbu build
nsmbu run
```

Vulkan notes, validation, and renderer smoke tests are in [vulkan.md](../developer/vulkan.md).

Profiling and benchmarks are in [performance.md](../developer/performance.md).

## Related

- [macos.md](macos.md) — Apple Silicon desktop build
- [android.md](android.md) — phone and tablet APK
- [ios.md](ios.md) — iOS build (requires a Mac host)
