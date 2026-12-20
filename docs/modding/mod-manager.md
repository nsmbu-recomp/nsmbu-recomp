# Recomp mod manager

The mod manager installs, enables, and configures packages from inside the game.
No game content is part of the repository or of published packages.
Mods that need game data read it from the player's own game files.

This page describes the manager shell as it works today.
Manager version **1.0.0**.

## Package kinds

| Kind | Status | Doc |
| --- | --- | --- |
| `cemu` | Live | [cemu.md](cemu.md) |
| `content` | Live | This page |

The manager installs a Cemu graphics or shader pack, and a content pack that replaces game files.
Native, guest, Lua, and settings packages are rejected.

## Player workflow

Open the in-game settings overlay (`` ` `` or F12, Cmd+, or Settings in the menu) and select **Mods**.
The tab manages packages that already sit in the mods folder.
There is no built-in gameplay catalogue and no cheat list.

**Open mods folder** opens `<host config directory>/mods` in the system file manager.
Put each pack in that folder as its own subdirectory.
The package `id` comes from the manifest.
The folder name can differ.
There is no in-game import step for a folder you drop in by hand.
The Mods tab rescans that folder about once per second while it is open.
Installed packages start disabled.
A pack listed in the launcher's ModsDB.ini is enabled at startup.
A pack you turned off stays off when that file does not name it.
Nothing from a package is loaded until it is enabled.
Enabling resolves required dependencies.
Missing versions, cycles, and declared conflicts produce an error.
The details show metadata, status, and bool, number, string, enum, and radio options.
A number option moves by its `step`.
A radio option shows one button for each choice.
The button text is the label.
The stored value is the choice.
String edits commit with Enter.
A content pack turns on or off without a restart.
A graphics pack needs a restart after enable, disable, or preset changes.
The Mods tab then shows **Restart to apply.** and **Restart**.
Disable a graphics pack and restart before replacing or removing its folder.
Replace the same folder id while disabled to update.
Configuration is preserved by ID.

### New mod

On desktop, **New mod** opens a dialog for **Name**, **Author**, **Version**, and **Description**.
**Name** starts as **Level mod**.
**Version** starts as `1.0.0`.
**Create** writes an empty content mod with those values, enables it, and remounts content.
The Mods tab expands the new row.
**Cancel** closes the dialog and writes nothing.
On desktop, **Edit Mod Metadata** on the expanded content mod reopens that dialog with the current **Name**, **Author**, **Version**, and **Description**.
**Save** writes those values into `manifest.json`.
The package `id` and folder stay the same when the display name changes.
**Cancel** leaves the manifest unchanged.
**Add level** sits under the list of levels in that row.
The picker lists every `.szs` under `content/Common/course_res_pack` in the active dump that is not already in this mod.
Each row shows the pack token and the English name from [level and map names](../game/world/levels.md).
The first cut uses the active NSMBU dump on USA or Europe.
New Super Luigi U packs under `content/RDashRes` are not listed.
**Add** copies that stock `.szs` into the mod folder.
The dump file stays unchanged.

Example for a mod named **Level mod** after packs `1-1` and `1-2` are added:

```text
mods/level-mod/
  manifest.json
  content/Common/course_res_pack/1-1.szs
  content/Common/course_res_pack/1-2.szs
```

The `id` is a slug of the mod name, such as `level-mod`.
If that folder already exists, the next id is `level-mod-2`.
If another enabled package already replaces that guest path, add refuses and names the other package.

The expanded row lists every level in that collection.
**Edit mod** starts off.
While it is off, the level buttons and **Hot reload level on change** stay hidden.
Check **Edit mod** to show those controls.
**Edit** opens that copied `.szs` in Pyamoto, not the dump file.
The editor is resolved from a saved `pyamotoPath`, then `pyamoto` on `PATH`, then a desktop entry or AppImage.
If Pyamoto is missing, the mod stays and the tab shows the copied path.
**Open** starts that course the same way `--open` does.
Android and iOS hide **New mod**, **Add level**, **Edit Mod Metadata**, and the level **Edit** button.

**Hot reload level on change** sits under **Edit mod** and starts off.
When it is off, a change to the copied `.szs` does not reload the live course.
When it is on and the live course is that pack, a change reloads the course in place.
The game waits until the copied `.szs` stops changing, then reloads.
Terrain, background items, tilesets, and actors update in that reload.
The world-map transition does not play.
**Reload** leaves the live course and enters that pack again.
That reload keeps the current area and entrance.
The world-map transition plays.
If Mario is on the world map, the next course enter reads the new bytes.
The reload path and the remaining in-place work are in [level hot reload](level-hot-reload.md).

`mods.json` stores package toggles in top-level `enabled` and option values in top-level `config`.
An older nested `profiles` object (or legacy `profiles.json`) still loads: the active profile's `enabled` and `config` move to the top level.
The next save writes the flat file and drops `profiles`, `active`, `builtins`, and `builtin_options`.
Disable all covers installed packages.
Explicit startup environment values, including zero, override saved choices at startup.

Storage is `<host config directory>`: `mods/<folder>/manifest.json` plus package files, and `mods.json`.
`NSMBU_MOD_MANAGER_DIR` selects isolated storage (same layout under that directory).
`NSMBU_NO_HOST_INPUT` skips user preferences and package storage unless an explicit manager directory is supplied for a test.
Package files live under the mods folder.
The original game files are not changed.
Game assets and saves are never committed, uploaded, or redistributed.

Test aids (only with `NSMBU_NO_HOST_INPUT`): `NSMBU_TEST_MOD_ENABLE=<id>` ticks that package's checkbox once when the Mods tab is drawn (with `NSMBU_TEST_OVERLAY=open:mods`).
It needs an explicit `NSMBU_MOD_MANAGER_DIR`, so it never applies to a player's storage.

## Shared manifest fields

There is no separate manifest schema file.
The fields below are what the manager reads.
Legacy Cemu and Loadiine packs often include `meta/meta.xml` (Wii U title metadata).
That file is **not** this manifest; see [meta-xml.md](meta-xml.md) for every `meta.xml` field and what this port uses.

| Field | Meaning |
| --- | --- |
| `format_version` | `1` for `cemu`. `1` or `2` for `content` |
| `id`, `name`, `version` | Stable lowercase ASCII identifier, display name, three-part version |
| `game_id` | `nsmbu-usa` (the runtime also verifies its exact RPX entry) |
| `author`, `description` | Optional display metadata |
| `minimum_manager_version` | Optional three-part minimum |
| `kind` | `cemu` or `content`. Any other kind is rejected |
| `dependencies` | Objects with `id` and optional `minimum_version`. `builtin:<id>` is rejected |
| `conflicts` | Package IDs. `builtin:<id>` is rejected |
| `options` | Typed defaults and names; numeric min/max/step or enum choices |

Kind-specific fields:

| Field | Kind | Doc |
| --- | --- | --- |
| `cemu_dir` | `cemu` | [cemu.md](cemu.md) |
| `content_dir` | `content` | Folder of replacement files, relative to the package root |

A content package needs `content_dir`.
The folder can start empty.
Content packages do not support dependencies or runtime options yet.
Two enabled content packs cannot replace the same guest path.

The desktop folder and file install workflow is the supported UI.
Online downloads and catalogues are outside this manager.

## Packaging a mod

A package is a folder, or a ZIP archive of that folder's contents renamed to `.nsmbumod`, with `manifest.json` at its root.
Packages you publish must not contain game files.
Cemu packs and content packs are copied locally by the player into the mods folder.
A level mod created from **New mod** starts empty.
**Add level** copies stock packs from the player's dump into that content folder.
See [cemu.md](cemu.md).

## Validation

`mod_packages` exercises install, missing dependencies, configuration, disable, and removal.
A package that names `builtin:` fails to install.
The next save drops leftover nested-profile and `builtins` keys.
The same test installs synthetic Cemu packs: preset validation and the restart-only lifecycle.
Content packs install, remount without a restart, and list replacement files on `View`.
`create_level_mod` writes an empty named collection and remounts it.
The create call stores name, author, version, and description in `manifest.json`.
`update_level_mod` rewrites those fields, keeps the package `id`, and leaves copied level files in place.
`add_level_mod` copies a stock pack into that folder, lists the replacement on `View`, and refuses a second enabled owner of that path.
A new mod starts with `watch_levels` off.
A file change then does not queue a reload until `set_level_watch` turns that flag on.
Install of native, guest, Lua, and settings kinds in the host test is asserted to fail.

`mod_cemu_startup` and `mod_cemu_backend` start the manager on prepared storage and check startup activation.
`mod_content_fs_off` and `mod_content_fs_on` call the guest filesystem HLE handlers against synthetic files.
`mod_cemu` covers `rules.txt` parsing.
All fixtures are synthetic.
These are host tests, not proof that a given community mod looks right in game.

## Public project references (checked 2026-10-06)

- [Zelda64Recomp](https://github.com/Zelda64Recomp/Zelda64Recomp): built-in manager UX reference.
- [Its mod template](https://github.com/Zelda64Recomp/MMRecompModTemplate/blob/main/mod.toml): manifest shape reference.
- [BlueWake mod documentation](https://github.com/chrissotraidis/bluewake/blob/main/docs/MODS.md): architectural research only.
- [ModernGekko](https://github.com/ExpansionPak/ModernGekko): loader research only; packages are not ABI-compatible here.

No source from those projects has been copied into this mod manager.
