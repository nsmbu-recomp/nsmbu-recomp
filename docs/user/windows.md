# Windows

NSMBU on Windows is an x86-64 build for Windows 10 or 11.
It uses Vulkan.

## Release install

Download the Windows zip from [GitHub Releases](https://github.com/nsmbu-recomp/nsmbu-recomp/releases).

Unzip it into a folder you can write to.
Start `NSMBU.exe`.

The first start opens the installer.
Each later start launches the game.

The installer uses the system file chooser.
You can also drag a file into the window and press Enter.

SmartScreen can block an unsigned program.
Choose **More info**, then **Run anyway**.

Hold Shift while you start **NSMBU** to repair the install, update the game, or choose a different file.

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

If the installer window cannot run, use `tools/Setup in a console window.bat`.
It asks the same questions.
