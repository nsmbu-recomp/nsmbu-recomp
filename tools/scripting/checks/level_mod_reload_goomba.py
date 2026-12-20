"""Open a 1-1 edit that puts a Goomba on a later platform, then reload in place.

    nsmbu-agent py -s goombareload checks/level_mod_reload_goomba.py

The Goomba stays on that platform after Open, after one in-place reload, and
after a second in-place reload. Mario can stand on the same platform.
"""
import json
import os
import shutil
import struct
from pathlib import Path

import nsmbu

ROOT = Path(__file__).resolve().parents[3]
PACK = "1-1"
SHOT_DIR = Path("/tmp/nsmbu-recomp/level-mod-reload-goomba")
MODS = SHOT_DIR / "manager"
MOD_DIR = MODS / "mods" / "level-mod"
COPY = MOD_DIR / "content" / "Common" / "course_res_pack" / "1-1.szs"
GOOMBA = 467
PLATFORM = 289
# Stock MapActor 146 is the first Goomba. The edit moves it onto platform 164
# and leaves the MapActor order unchanged, so the platform row stays later.
GOOMBA_INDEX = 146
GOOMBA_XY = (896, 768)
SPAWN_X = 904.0
GROUND_Y = -848.0
PLATFORM_Y = -784.0


def fail(message):
    raise nsmbu.GameError(message)


def yaz0_decode(data):
    if data[:4] != b"Yaz0":
        return data
    size = struct.unpack(">I", data[4:8])[0]
    src = 16
    dst = bytearray()
    while len(dst) < size:
        flags = data[src]
        src += 1
        for bit in range(8):
            if len(dst) >= size:
                break
            if flags & (0x80 >> bit):
                dst.append(data[src])
                src += 1
            else:
                b1, b2 = data[src], data[src + 1]
                src += 2
                dist = ((b1 & 0x0F) << 8) | b2
                n = b1 >> 4
                if n == 0:
                    n = data[src] + 0x12
                    src += 1
                else:
                    n += 2
                start = len(dst) - dist - 1
                for i in range(n):
                    dst.append(dst[start + i])
    return bytes(dst)


def yaz0_encode(data):
    out = bytearray(b"Yaz0")
    out += struct.pack(">I", len(data))
    out += b"\x00" * 8
    i = 0
    while i < len(data):
        chunk = data[i : i + 8]
        flags = 0
        for bit in range(len(chunk)):
            flags |= 0x80 >> bit
        out.append(flags)
        out += chunk
        i += 8
    return bytes(out)


def sarc_entries(data):
    be = data[6] == 0xFE
    u16 = lambda at: struct.unpack(">H" if be else "<H", data[at : at + 2])[0]
    u32 = lambda at: struct.unpack(">I" if be else "<I", data[at : at + 4])[0]
    data_off = u32(0x0C)
    count = u16(0x1A)
    names = 0x20 + count * 16 + 8
    rows = []
    for i in range(count):
        e = 0x20 + i * 16
        attr = u32(e + 4)
        begin = u32(e + 8)
        end = u32(e + 12)
        at = names + (attr & 0xFFFF) * 4
        nend = data.find(b"\x00", at)
        rows.append((data[at:nend].decode(), data_off + begin, data_off + end))
    return rows


def stock_pack():
    for candidate in (
        ROOT / "game" / "active" / "content" / "Common" / "course_res_pack" / "1-1.szs",
        ROOT / "game" / "usa-1.3.0" / "content" / "Common" / "course_res_pack" / "1-1.szs",
    ):
        if candidate.is_file():
            return candidate
    fail("stock 1-1.szs is missing")


def patch_course(course):
    pairs = [struct.unpack(">II", course[i * 8 : i * 8 + 8]) for i in range(15)]
    off, size = pairs[7]
    count = (size - 4) // 0x18
    if GOOMBA_INDEX >= count:
        fail(f"MapActor {GOOMBA_INDEX} missing, count={count}")
    buf = bytearray(course)
    row = off + GOOMBA_INDEX * 0x18
    typ = struct.unpack(">H", buf[row : row + 2])[0]
    if typ != 0:
        fail(f"MapActor {GOOMBA_INDEX} is type {typ}, not a Goomba")
    struct.pack_into(">HH", buf, row + 2, GOOMBA_XY[0], GOOMBA_XY[1])
    return bytes(buf)


def course_span(archive, base):
    entries = {name: (begin, end) for name, begin, end in sarc_entries(archive)}
    if "course/course1.bin" in entries:
        begin, end = entries["course/course1.bin"]
        return base + begin, base + end
    if PACK not in entries:
        fail("1-1 pack has no course archive")
    begin, end = entries[PACK]
    inner = archive[begin:end]
    if inner[:4] == b"Yaz0":
        fail("nested 1-1 course archive is compressed")
    inner_entries = {name: (ib, ie) for name, ib, ie in sarc_entries(inner)}
    if "course/course1.bin" not in inner_entries:
        fail("stock 1-1 course archive has no course1.bin")
    ib, ie = inner_entries["course/course1.bin"]
    return base + begin + ib, base + begin + ie


def build_edited_pack():
    outer = bytearray(yaz0_decode(stock_pack().read_bytes()))
    begin, end = course_span(outer, 0)
    course = bytes(outer[begin:end])
    if course[:4] == b"Yaz0":
        fail("course1.bin is compressed")
    outer[begin:end] = patch_course(course)
    return yaz0_encode(bytes(outer))


def write_mod(pack_bytes):
    if SHOT_DIR.exists():
        shutil.rmtree(SHOT_DIR)
    SHOT_DIR.mkdir(parents=True)
    COPY.parent.mkdir(parents=True)
    COPY.write_bytes(pack_bytes)
    (MOD_DIR / "manifest.json").write_text(
        "{\n"
        '  "author": "check",\n'
        '  "content_dir": "content",\n'
        '  "format_version": 2,\n'
        '  "game_id": "nsmbu-usa",\n'
        '  "id": "level-mod",\n'
        '  "kind": "content",\n'
        '  "minimum_manager_version": "1.0.0",\n'
        '  "name": "Level mod",\n'
        '  "version": "1.0.0"\n'
        "}\n"
    )
    (MODS / "mods.json").write_text(
        "{\n"
        '  "config": {},\n'
        '  "enabled": {"level-mod": true},\n'
        '  "format_version": 1,\n'
        '  "hot_reload": false,\n'
        '  "watch_levels": {"level-mod": false}\n'
        "}\n"
    )


def rows_of(profile):
    rows = [row for row in nsmbu.actor_rows(limit=64, radius=0) if int(row["profile"]) == profile]
    rows.sort(key=lambda row: (float(row["x"]), float(row["y"])))
    return rows


def standing():
    nsmbu.wait_course(pack=PACK, timeout=180)
    nsmbu.wait_frames(40)
    status = nsmbu.status()
    player = status.player or {}
    if not status.course or float(player.get("y", 0)) >= -200:
        fail(f"course not standing: {status}")
    return status


def edited_goomba(label):
    goombas = rows_of(GOOMBA)
    platforms = [row for row in rows_of(PLATFORM) if abs(float(row["x"]) - SPAWN_X) < 40]
    print(f"{label}_goombas={json.dumps(goombas)}", flush=True)
    print(f"{label}_platforms={json.dumps(platforms)}", flush=True)
    nsmbu.screenshot(str(SHOT_DIR / f"{label}.png"))
    if not goombas:
        fail(f"{label}: no Goomba")
    if not platforms:
        fail(f"{label}: platform under the edited Goomba is missing")
    # The Goomba walks after spawn, so the pose check uses the platform height
    # and a span that still covers that platform.
    on_platform = [
        row
        for row in goombas
        if abs(float(row["y"]) - PLATFORM_Y) <= 16 and abs(float(row["x"]) - SPAWN_X) <= 80
    ]
    print(f"{label}_on_platform={json.dumps(on_platform)}", flush=True)
    if not on_platform:
        nearest = min(goombas, key=lambda row: abs(float(row["x"]) - SPAWN_X))
        if abs(float(nearest["y"]) - GROUND_Y) < 8:
            fail(f"{label}: edited Goomba stayed on the ground: {nearest}")
        fail(f"{label}: edited Goomba is not on the platform: {nearest}")
    return on_platform[0]


def stand_on_platform(label):
    nsmbu.settings(cheatsEnabled=True, noclip=True, infiniteTime=True)
    nsmbu.teleport(SPAWN_X, PLATFORM_Y + 16)
    nsmbu.wait_frames(4)
    nsmbu.settings(noclip=False)
    nsmbu.wait_frames(45)
    player = nsmbu.status().player or {}
    x = float(player.get("x", 0))
    y = float(player.get("y", 0))
    print(f"{label}_stand=({x:.1f},{y:.1f})", flush=True)
    nsmbu.screenshot(str(SHOT_DIR / f"{label}.png"))
    player = nsmbu.status().player or {}
    x = float(player.get("x", 0))
    y = float(player.get("y", 0))
    print(f"{label}_stand_after_shot=({x:.1f},{y:.1f})", flush=True)
    if abs(y - GROUND_Y) <= 8:
        fail(f"{label}: Mario stayed on the old ground: ({x:.1f},{y:.1f})")
    if y < -830 or abs(x - SPAWN_X) > 40:
        fail(f"{label}: Mario is not on the edited platform: ({x:.1f},{y:.1f})")
    return x, y


def reload_goomba(label):
    nsmbu.soft_reload(inplace=True)
    nsmbu.wait_frames(20)
    standing()
    return edited_goomba(label)


def main():
    write_mod(build_edited_pack())
    os.environ["NSMBU_MOD_MANAGER_DIR"] = str(MODS)
    nsmbu.watch(quiet=8)
    print(nsmbu.open(PACK), flush=True)
    standing()
    nsmbu.fail_when(nsmbu.left_course, "mario died")
    nsmbu.fail_when(nsmbu.left_pack(PACK), "left 1-1")
    enter = edited_goomba("01-enter")
    stand_on_platform("02-enter-stand")
    reload = reload_goomba("03-reload")
    if abs(float(reload["y"]) - float(enter["y"])) > 8:
        fail(f"reload changed the Goomba height: enter={enter} reload={reload}")
    stand_on_platform("04-reload-stand")
    again = reload_goomba("05-reload-again")
    if abs(float(again["y"]) - float(enter["y"])) > 8:
        fail(f"second reload changed the Goomba height: enter={enter} reload={again}")
    print("ok", flush=True)
    nsmbu.close()


if __name__ == "__main__":
    try:
        main()
    except Exception:
        try:
            nsmbu.close()
        except Exception:
            pass
        raise
