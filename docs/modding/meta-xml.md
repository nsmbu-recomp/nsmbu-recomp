# Wii U `meta/meta.xml`

Many community mods still ship a `meta/` folder beside `content/`, copied from a Wii U game dump or a Cemu/Loadiine pack.
The file `meta/meta.xml` is the Wii U **title metadata** format.
It is **not** the native mod manager manifest; that is [`manifest.json`](mod-manager.md#shared-manifest-fields) (and optional Cemu `rules.txt` `[Definition]` metadata).

This page lists every field in a typical NSMBU-era `meta.xml`, what they meant on hardware, and what **NSMBU recomp** actually reads.

Primary community references (checked 2026-12-19):

- [WiiUBrew — meta.xml](https://wiiubrew.org/wiki/Meta.xml)
- [WiiUBrew — Title](https://wiiubrew.org/wiki/Title) (title ID, group ID, product code, region)
- [1Retro — Wii U media spec](https://docs.1retro.com/specifications/media/wii-u/) (region bitmask details)

## File shape

- XML declaration, then root element `<menu type="complex" access="777">`.
- Each child tag names one field.
- Attributes on children follow Nintendo’s schema, for example `type="unsignedInt" length="4"` or `type="hexBinary" length="8"`.
- Values are either decimal integers (`unsignedInt`), ASCII strings (`string`), or fixed-width **hex strings** (`hexBinary`) with **no** `0x` prefix.
- On hardware, `code/app.xml` holds overlapping identity fields; `meta.xml` is what the System Menu shows (names, icon path siblings under `meta/`, ratings, and so on).
- A few titles use an `app`-rooted copy of `app.xml` instead of this `menu` layout; NSMBU uses the usual `menu` form.

## What this port uses

| Location | Behavior |
| --- | --- |
| **Game folder** `meta/meta.xml` | Required for setup (folder validation). The installer and runtime read **`title_id`** and **`title_version`** (from `code/app.xml` first when present, else `meta/meta.xml`). Portable save states store both in the header ([portable save states](../features/portable-save-states.md)). |
| **Guest paths** `/vol/meta/...` | Always mapped to the **game** folder, never to mod overlays ([`runtime/src/hle/fs.cpp`](../../runtime/src/hle/fs.cpp)). |
| **Content mods** under the mods folder | On import and at runtime, only files under the package **`content_dir`** replace guest files under `/vol/content/`. A `meta/` tree in the mod folder is **ignored** ([`runtime/src/mods/content.cpp`](../../runtime/src/mods/content.cpp)). |
| **Cemu graphics packs** | `meta/` is rejected for `kind: cemu` installs ([`runtime/src/mods/cemu_pack.cpp`](../../runtime/src/mods/cemu_pack.cpp)). |

For native modding, put display name, author, and version in **`manifest.json`** or in `rules.txt` `name` / `description` / `version` inside `[Definition]`.
Editing `longname_*` inside a mod’s `meta/meta.xml` does not change how the in-game Mods tab labels the package.

### NSMBU reference values (stock USA 1.3.0)

Use these when you read a dump or compare a mod’s metadata to retail.

| Field | Typical USA 1.3.0 value | Notes |
| --- | --- | --- |
| `product_code` | `WUP-U-ARPE` | `WUP` platform, type letter (`U` updateable game), locale suffix |
| `title_id` | `0005000010101D00` | Also written `00050000-10101D00` in title databases |
| `group_id` | `0000101D` | Lower 16 bits often match the middle of the lower title ID |
| `title_version` | `64` | Europe 1.3.0 uses `80` and `0005000010101E00`; see [build maps](../developer/builds.md) |
| `company_code` | `0001` | Nintendo |
| `region` | `00000002` | USA bitmask; `00000004` EUR, `00000001` JPN, `00000007` all three, `FFFFFFFF` region-free placeholder |
| `os_version` | (varies) | Title ID of the system firmware the title targets |
| `common_save_size` / `account_save_size` | (varies) | Declared save sizes; the live save image size is fixed in this port |

**Update folders:** On Wii U, update `meta.xml` often carries the **base** game’s `title_id`, while `code/app.xml` and the TMD carry the update title (`0005000e…`).
The installer follows that rule when it checks your dump.

### Example: Cloudy SMBU 2

A Cemu-style pack may ship:

```text
mods/Cloudy SMBU 2/
  rules.txt          # [Definition] name, version, titleIds, …
  content/           # course and asset replacements (what the port loads)
  meta/meta.xml      # Wii U menu metadata (ignored on native import)
```

In that mod, `longname_en` and `shortname_en` spell **CLOUDY SUPER MARIO BROS.
U 2**, and `title_id` stays on the USA NSMBU id.
That helped Loadiine/Cemu channels; here the Mods tab shows the name from `rules.txt` / `manifest.json`, not from `meta.xml`.

## Root attributes

| Attribute | Meaning |
| --- | --- |
| `type` | `complex` for standard application metadata |
| `access` | Unix-style permission string used in Nintendo’s tooling (commonly `777` on dumps) |

## Field reference

Types and sizes match [WiiUBrew](https://wiiubrew.org/wiki/Meta.xml).
Descriptions note hardware behavior; “Port” states whether NSMBU recomp reads the field from the **game** folder.

### Identity and versioning

| Field | Type | Size | Description | Port |
| --- | --- | --- | --- | --- |
| `version` | unsignedInt | 4 | Meta file format / update-meta variant (often `32` or `33` on dumps) | No |
| `product_code` | string | 32 | Retail code `WUP-X-****` | No |
| `content_platform` | string | 32 | Platform string (`WUP`) | No |
| `company_code` | string | 8 | Publisher company code (`0001` Nintendo) | No |
| `mastering_date` | string | 32 | Disc mastering date when applicable | No |
| `title_version` | unsignedInt | 4 | Title version number (decimal in file) | **Yes** |
| `title_id` | hexBinary | 8 | 8-byte title ID, upper then lower (16 hex chars) | **Yes** |
| `group_id` | hexBinary | 4 | 4-byte group ID | No |

### Launch, visibility, and install flags

| Field | Type | Size | Description | Port |
| --- | --- | --- | --- | --- |
| `logo_type` | unsignedInt | 4 | Boot logo type | No |
| `app_launch_type` | hexBinary | 4 | `00000000` menu launch; `00000001` autoboot | No |
| `invisible_flag` | hexBinary | 4 | System Menu visibility / uninstall behavior | No |
| `no_managed_flag` | hexBinary | 4 | Unknown | No |
| `no_event_log` | hexBinary | 4 | Unknown | No |
| `no_icon_database` | hexBinary | 4 | Unknown | No |
| `launching_flag` | hexBinary | 4 | Unknown launch-related flags | No |
| `install_flag` | hexBinary | 4 | Unknown install flags | No |
| `closing_msg` | unsignedInt | 4 | Unknown | No |
| `direct_boot` | unsignedInt | 4 | Unknown direct-boot flag | No |

### System, BOSS, and sizes

| Field | Type | Size | Description | Port |
| --- | --- | --- | --- | --- |
| `boss_id` | hexBinary | 8 | SpotPass BOSS application id | No |
| `os_version` | hexBinary | 8 | Required system title (as title ID) | No |
| `app_size` | hexBinary | 8 | Declared application size | No |
| `common_save_size` | hexBinary | 8 | Shared save size (bytes) | No |
| `account_save_size` | hexBinary | 8 | Per-account save size (bytes) | No |
| `common_boss_size` | hexBinary | 8 | Shared BOSS storage size | No |
| `account_boss_size` | hexBinary | 8 | Per-account BOSS storage size | No |
| `save_no_rollback` | unsignedInt | 4 | Save rollback policy | No |

### Online, manuals, and Miiverse-era keys

| Field | Type | Size | Description | Port |
| --- | --- | --- | --- | --- |
| `join_game_id` | hexBinary | 4 | Unknown multiplayer join id | No |
| `join_game_mode_mask` | hexBinary | 8 | Unknown join mode mask | No |
| `bg_daemon_enable` | unsignedInt | 4 | Background daemon (`0` / `1`) | No |
| `olv_accesskey` | unsignedInt | 4 | Miiverse / OLV access key | No |
| `wood_tin` | unsignedInt | 4 | Unknown Nintendo online key | No |
| `e_manual` | unsignedInt | 4 | E-manual present (`0` / `1`) | No |
| `e_manual_version` | unsignedInt | 4 | E-manual version | No |
| `eula_version` | unsignedInt | 4 | EULA version | No |

### Region and parental controls

| Field | Type | Size | Description | Port |
| --- | --- | --- | --- | --- |
| `region` | hexBinary | 4 | Region bitmask; see [Title — Region](https://wiiubrew.org/wiki/Title#Region) | No |
| `pc_cero` | unsignedInt | 4 | CERO rating for parental controls | No |
| `pc_esrb` | unsignedInt | 4 | ESRB | No |
| `pc_bbfc` | unsignedInt | 4 | BBFC / PEGI UK | No |
| `pc_usk` | unsignedInt | 4 | USK | No |
| `pc_pegi_gen` | unsignedInt | 4 | PEGI general | No |
| `pc_pegi_fin` | unsignedInt | 4 | PEGI Finland | No |
| `pc_pegi_prt` | unsignedInt | 4 | PEGI Portugal | No |
| `pc_pegi_bbfc` | unsignedInt | 4 | PEGI BBFC slot | No |
| `pc_cob` | unsignedInt | 4 | Colombian board | No |
| `pc_grb` | unsignedInt | 4 | GRB (Korea) | No |
| `pc_cgsrr` | unsignedInt | 4 | CGSRR (Taiwan) | No |
| `pc_oflc` | unsignedInt | 4 | OFLC (Australia) | No |
| `pc_reserved0` … `pc_reserved3` | unsignedInt | 4 | Reserved parental-control slots | No |

### Supported accessories

| Field | Type | Size | Description | Port |
| --- | --- | --- | --- | --- |
| `ext_dev_nunchaku` | unsignedInt | 4 | Wii Remote + Nunchuk (`0` / `1`) | No |
| `ext_dev_classic` | unsignedInt | 4 | Classic Controller | No |
| `ext_dev_urcc` | unsignedInt | 4 | URCC dev hardware | No |
| `ext_dev_board` | unsignedInt | 4 | Unknown extension | No |
| `ext_dev_usb_keyboard` | unsignedInt | 4 | USB keyboard | No |
| `ext_dev_etc` | unsignedInt | 4 | Other extension devices | No |
| `ext_dev_etc_name` | string | 512 | Name string for `ext_dev_etc` | No |

### Platform services

| Field | Type | Size | Description | Port |
| --- | --- | --- | --- | --- |
| `drc_use` | unsignedInt | 4 | GamePad use (`0` / `1`) | No |
| `network_use` | unsignedInt | 4 | Network use (`0` / `1`) | No |
| `online_account_use` | unsignedInt | 4 | Nintendo Network account use (`0` / `1`) | No |
| `reserved_flag0` … `reserved_flag7` | hexBinary | 4 | Reserved flags | No |

### Localized names and publisher

Language suffixes follow Nintendo’s Wii U set: `ja`, `en`, `fr`, `de`, `it`, `es`, `zhs`, `ko`, `nl`, `pt`, `ru`, `zht`.

| Field pattern | Type | Max length | Description | Port |
| --- | --- | --- | --- | --- |
| `longname_<lang>` | string | 512 | Full title on System Menu | No |
| `shortname_<lang>` | string | 256 | Short title | No |
| `publisher_<lang>` | string | 256 | Publisher name | No |

Empty strings mean “unused for this region’s disc”.

### Add-on unique IDs

| Field | Type | Size | Description | Port |
| --- | --- | --- | --- | --- |
| `add_on_unique_id0` … `add_on_unique_id31` | hexBinary | 4 | DLC / add-on registration slots; slot `0` often repeats `group_id` on base games | No |

Mods that add DLC-like content on hardware used these; this port does not consult them for loading files.

## Related files in `meta/`

Retail dumps also include files such as `iconTex.tga` (menu icon) beside `meta.xml`.
The port may read **`meta/iconTex.tga`** from the **game** folder for window icon display.
Content mods do not override `meta/` paths today.

## See also

- [Mod manager](mod-manager.md) — `manifest.json`, content packs, and Cemu import
- [Build maps](../developer/builds.md) — title IDs and versions per regional build
- [Cemu packs](cemu.md) — when `rules.txt` is metadata vs graphics rules
