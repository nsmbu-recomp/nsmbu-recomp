# `rp_personal_savedata.dat`

Reference for the per-account personal save file.
Addresses are USA v1.3.0.
Decompiled sources live in `vendor/decomp/src/system/SaveMgr.cpp` and `vendor/decomp/include/system/SaveMgr.h`.

## What it is

`rp_personal_savedata.dat` is an 8-byte file on the account save mount (`save_act://`).
It is not story progress, slot data, coins, or map state.
That data lives in `common/rp_savedata.dat` (`SaveData`, size `0xB134`).

On this port the path is:

`nsmbu/save/user/rp_personal_savedata.dat`

Setup and Android treat the presence of this file as “an NSMBU save is installed.”
Scripted boots seed it from `game/scripting-save/user/rp_personal_savedata.dat`.

## On-disk layout

| Offset | Size | Field | Notes |
| --- | ---: | --- | --- |
| `0x0` | 1 | `version` | `0` when zeroed, else `1` or `2` |
| `0x1` | 3 | padding | always `00 00 00` in known dumps |
| `0x4` | 4 | `crc32` | CRC32 of the first 4 bytes |

The first byte is the version.
The next three bytes are padding.
The last four bytes are the CRC32 trailer in big-endian byte order (same trailer pattern as `SaveData` blocks).
`SaveMgr` load verifies that trailer with `0x029E2924`.
`SaveMgr` save recomputes it with `0x029E2994` before the write.

Examples on this machine:

- Scripting seed: `01 00 00 00 99 f8 b8 79` → version `1`, CRC `0x99f8b879`
- A played `nsmbu/save` copy: `02 00 00 00 8b 4d 17 97` → version `2`, CRC `0x8b4d1797`

## `SaveMgr` buffer

`SaveMgr` (`0x101E7DA4`) holds a pointer at `+0x28` (`mPersonalSavedata`) to an 8-byte heap block.
Boot save state 5 loads the file into that block.
State 6 writes it back.

| State | Kicker | Body | Path | Size |
| ---: | --- | --- | --- | ---: |
| 5 | `0x029D82D4` `startReadPersonalSavedata` | `0x029D9AD8` `readPersonalSavedata` | `save_act://rp_personal_savedata.dat` | 8 |
| 6 | `0x029D8394` `startWritePersonalSavedata` | `0x029D9CBC` `writePersonalSavedata` | `save_act://rp_personal_savedata.dat` | 8 |

Related helpers:

| Address | Symbol | Role |
| --- | --- | --- |
| `0x029D8264` | `setPersonalSavedataVersion` | store `version` from `r4` |
| `0x029D9ABC` | `normalizePersonalSavedataVersion` | after a good load, clamp `version` to at most `2` |
| `0x029D6F54` | `clearPersonalSavedata` | `OSBlockSet` the 8-byte block to zero |

Kickers only run when `mStatus` (`+0x14`) is `cStatus_Ready` (0).
They set `mStatus` to reading or writing and signal the delegate thread with the state id.

## Version meaning

`version` is an account-level first-run milestone, not a file-format revision of `rp_savedata.dat`.

- `0`: buffer cleared (missing or failed personal file, or ctor path through `clearPersonalSavedata`)
- `1`: first milestone written
- `2`: second milestone written (current max)

After a successful CRC check, `normalizePersonalSavedataVersion` keeps `1` or `2` and clamps any larger value down to `2`.

Writers call `setPersonalSavedataVersion` then `startWritePersonalSavedata`:

| Site | Behavior |
| --- | --- |
| `0x0299102C` | if `version != 1`, set `1` and kick the write; if already `1`, take a different UI state |
| `0x029910E0` | same pattern for `2` |
| `0x025EA960` | layout path: if local flag `+0x39 == 0` write `2`, else write `1`, then kick the write |

The exact player-facing step for milestone `1` versus `2` is not named in the sources yet.
Nearby code uses layout / `PaCursor` state changes, so the milestones gate title or first-boot UI, not course unlocks.

## Not the custom-course channel

`save_act://` can hold other account files (for example `course/course%d.bin` records keyed by a `world-course` pack name).
That channel is separate from the 8-byte `rp_personal_savedata.dat` blob.
See [course.md](course.md#custom-course-channel-save-device-coursecoursedbin) for the course-record path.
Do not treat `ResMgr::sInstance` (`0x101E7D94`) as this 8-byte file.

## Port paths

| Role | Path |
| --- | --- |
| Live save | `nsmbu/save/user/rp_personal_savedata.dat` |
| Scripting seed | `game/scripting-save/user/rp_personal_savedata.dat` |
| Main progress | `nsmbu/save/common/rp_savedata.dat` |

Also see [intro-skip.md](../modding/intro-skip.md#save-and-file-loading-re) for the boot save chain that loads personal data before `rp_savedata.dat`.

## Sketch (not verified)

Replace these with real C++ under `/decompile` when you want verified bodies.

### `startWritePersonalSavedata` (`0x029D8394`)

```
if (mStatus != Ready)
    return
mStatus = Writing          // 2
mDelegateThread->sendMessage(6, cNoBlock)
```

### `readPersonalSavedata` (`0x029D9AD8`)

```
open save_act device / path "save_act://rp_personal_savedata.dat"
if open failed:
    mReadError = FileDeviceUnavailable (1)
    clearPersonalSavedata()
    finish / close
    return
read 8 bytes into mPersonalSavedata
if read failed:
    mReadError = FileUnavailable (-1)
    finish
    return
if size != 8:
    mReadError = FileInvalid (-2)
    finish
    return
if !verifyCrcTrailer(mPersonalSavedata, 8):   // 0x029E2924
    // treat as invalid path (see listing)
    ...
normalizePersonalSavedataVersion()             // clamp version <= 2
mReadError = OK
finish / unmount
```

### `writePersonalSavedata` (`0x029D9CBC`)

```
recomputeCrcTrailer(mPersonalSavedata, 8)      // 0x029E2994
open save_act for write
if open failed:
    mWriteError = FileDeviceUnavailable (-1)
    finish
    return
write 8 bytes from mPersonalSavedata
if write failed or size != 8:
    mWriteError = FileWriteFailed (-2)
    finish
    return
mWriteError = OK
finish / flush / unmount
```
