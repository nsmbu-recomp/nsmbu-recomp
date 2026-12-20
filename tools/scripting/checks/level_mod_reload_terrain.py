"""Hot-reload a 1-1 terrain, background, tileset, and actor-archive edit in place.

    nsmbu-agent py -s terrainreload checks/level_mod_reload_terrain.py
"""
import os
import shutil
import struct
from pathlib import Path

import nsmbu

ROOT = Path(__file__).resolve().parents[3]
PACK = "1-1"
SHOT_DIR = Path("/tmp/nsmbu-recomp/level-mod-reload-terrain")
MODS = SHOT_DIR / "manager"
MOD_DIR = MODS / "mods" / "level-mod"
COPY = MOD_DIR / "content" / "Common" / "course_res_pack" / "1-1.szs"
# Start ground in 1-1 is layer 1, tile y 53, world y -848.
# The edit adds a raised ground block whose top is tile y 50, world y -800.
LAYER = "course/course1_bgdatL1.bin"
BLOCK = (0x2000, 36, 50, 6, 2)
STAND_X = 624.0
STAND_Y = -800.0
GROUND_Y = -848.0
# A start-area background strip. Moving it changes the picture if layer 1 reloads.
BG_TYPE = 0x002D
BG_FROM = (34, 37)
BG_TO = (34, 32)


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
        file_hash = u32(e)
        attr = u32(e + 4)
        begin = u32(e + 8)
        end = u32(e + 12)
        at = names + (attr & 0xFFFF) * 4
        nend = data.find(b"\x00", at)
        rows.append((data[at:nend].decode(), data[data_off + begin : data_off + end], attr, file_hash))
    return rows, u32(0x1C)


def sarc_hash(name, hash_key):
    value = 0
    for byte in name.encode():
        value = (value * hash_key + byte) & 0xFFFFFFFF
    return value


def sarc_pack(entries, hash_key):
    rows = []
    for name, blob, attr, _file_hash in entries:
        rows.append((sarc_hash(name, hash_key), name, blob, attr))
    rows.sort(key=lambda row: row[0])
    names = bytearray()
    name_offs = []
    for _hash, name, _payload, _attr in rows:
        name_offs.append(len(names) // 4)
        names += name.encode() + b"\x00"
        while len(names) % 4:
            names.append(0)
    fat = 0x20 + len(rows) * 16
    fnt = fat + 8
    data_off = fnt + len(names)
    while data_off % 0x20:
        data_off += 1
    payload = bytearray()
    spans = []
    for _hash, _name, blob, _attr in rows:
        while (data_off + len(payload)) % 0x20:
            payload.append(0)
        begin = len(payload)
        payload += blob
        spans.append((begin, len(payload)))
    out = bytearray(data_off + len(payload))
    out[0:4] = b"SARC"
    struct.pack_into(">HH", out, 4, 0x14, 0xFEFF)
    struct.pack_into(">I", out, 8, len(out))
    struct.pack_into(">I", out, 0x0C, data_off)
    struct.pack_into(">HH", out, 0x10, 0x0100, 0)
    out[0x14:0x18] = b"SFAT"
    struct.pack_into(">HH", out, 0x18, 0x0C, len(rows))
    struct.pack_into(">I", out, 0x1C, hash_key)
    for i, ((file_hash, _name, _blob, attr), name_off, (begin, end)) in enumerate(
        zip(rows, name_offs, spans)
    ):
        e = 0x20 + i * 16
        struct.pack_into(">I", out, e, file_hash)
        struct.pack_into(">I", out, e + 4, 0x01000000 | name_off)
        struct.pack_into(">I", out, e + 8, begin)
        struct.pack_into(">I", out, e + 12, end)
    out[fat : fat + 4] = b"SFNT"
    struct.pack_into(">HH", out, fat + 4, 8, 0)
    out[fnt : fnt + len(names)] = names
    out[data_off:] = payload
    return bytes(out)


def stock_pack():
    for candidate in (
        ROOT / "game" / "active" / "content" / "Common" / "course_res_pack" / "1-1.szs",
        ROOT / "game" / "usa-1.3.0" / "content" / "Common" / "course_res_pack" / "1-1.szs",
    ):
        if candidate.is_file():
            return candidate
    fail("stock 1-1.szs is missing")


def layer_objects(data):
    rows = []
    i = 0
    while i + 2 <= len(data):
        typ = struct.unpack(">H", data[i : i + 2])[0]
        if typ == 0xFFFF:
            return rows, data[i:]
        if i + 16 > len(data):
            fail("layer file ends inside an object")
        rows.append(bytearray(data[i : i + 16]))
        i += 16
    fail("layer file has no end marker")


def edit_layer(data):
    rows, tail = layer_objects(data)
    moved = False
    for row in rows:
        typ, x, y = struct.unpack(">HHH", row[:6])
        if typ == BG_TYPE and (x, y) == BG_FROM:
            struct.pack_into(">HH", row, 2, BG_TO[0], BG_TO[1])
            moved = True
            break
    if not moved:
        fail("start background strip is missing")
    block = bytearray(16)
    struct.pack_into(">HHHHH", block, 0, *BLOCK)
    rows.append(block)
    out = bytearray()
    for row in rows:
        out += row
    out += tail
    return bytes(out)


def build_stock_copy():
    return stock_pack().read_bytes()


def add_probe_file(payload, label):
    if payload[:4] == b"Yaz0":
        fail(f"{label} archive is compressed")
    entries, hash_key = sarc_entries(payload)
    if any(name == "hotreload_probe.bin" for name, _blob, _attr, _hash in entries):
        fail(f"{label} already has the probe file")
    entries.append(("hotreload_probe.bin", b"hotreload", 0x01000000, 0))
    return sarc_pack(entries, hash_key)


def build_edited_pack(archives=False):
    outer = yaz0_decode(stock_pack().read_bytes())
    entries, hash_key = sarc_entries(outer)
    rebuilt = []
    found = False
    tileset = False
    actor = False
    for name, payload, attr, file_hash in entries:
        if name == PACK:
            inner = payload
            if inner[:4] == b"Yaz0":
                fail("nested 1-1 course archive is compressed")
            inner_entries, inner_hash = sarc_entries(inner)
            new_inner = []
            for iname, iblob, iattr, ihash in inner_entries:
                if iname == LAYER:
                    iblob = edit_layer(iblob)
                    found = True
                new_inner.append((iname, iblob, iattr, ihash))
            rebuilt.append((name, sarc_pack(new_inner, inner_hash), attr, file_hash))
            continue
        if archives and name == "Pa1_1-1_1":
            payload = add_probe_file(payload, name)
            tileset = True
        if archives and name == "kuribo":
            payload = add_probe_file(payload, name)
            actor = True
        rebuilt.append((name, payload, attr, file_hash))
    if not found:
        fail("stock 1-1 has no layer 1 file")
    if archives and not tileset:
        fail("stock 1-1 has no Pa1_1-1_1 tileset")
    if archives and not actor:
        fail("stock 1-1 has no kuribo archive")
    return yaz0_encode(sarc_pack(rebuilt, hash_key))


def write_mod_tree():
    if SHOT_DIR.exists():
        shutil.rmtree(SHOT_DIR)
    SHOT_DIR.mkdir(parents=True)
    COPY.parent.mkdir(parents=True)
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


def standing():
    nsmbu.wait_course(pack=PACK, timeout=180)
    nsmbu.wait_frames(40)
    status = nsmbu.status()
    player = status.player or {}
    if not status.course or float(player.get("y", 0)) >= -200:
        fail(f"course not standing: {status}")
    return status


def stand_on_edit(label):
    nsmbu.settings(cheatsEnabled=True, noclip=True, infiniteTime=True)
    nsmbu.teleport(STAND_X, STAND_Y + 16)
    nsmbu.wait_frames(4)
    nsmbu.settings(noclip=False)
    nsmbu.wait_frames(45)
    status = nsmbu.status()
    player = status.player or {}
    x = float(player.get("x", 0))
    y = float(player.get("y", 0))
    print(f"{label}_stand=({x:.1f},{y:.1f}) status={status}", flush=True)
    nsmbu.screenshot(str(SHOT_DIR / f"{label}.png"))
    if abs(y - GROUND_Y) <= 8:
        fail(f"{label}: Mario stayed on the old ground: ({x:.1f},{y:.1f})")
    if abs(y - STAND_Y) > 12 or abs(x - STAND_X) > 24:
        fail(f"{label}: Mario is not on the edited platform: ({x:.1f},{y:.1f})")
    return x, y


def main():
    write_mod_tree()
    COPY.write_bytes(build_stock_copy())
    os.environ["NSMBU_MOD_MANAGER_DIR"] = str(MODS)
    nsmbu.watch(quiet=8)
    print(nsmbu.open(PACK), flush=True)
    standing()
    nsmbu.fail_when(nsmbu.left_course, "mario died")
    nsmbu.fail_when(nsmbu.left_pack(PACK), "left 1-1")
    nsmbu.screenshot(str(SHOT_DIR / "01-stock.png"))
    COPY.write_bytes(build_edited_pack())
    nsmbu.soft_reload(inplace=True)
    nsmbu.wait_frames(20)
    standing()
    nsmbu.screenshot(str(SHOT_DIR / "02-reload.png"))
    stand_on_edit("03-reload-stand")
    COPY.write_bytes(build_edited_pack(archives=True))
    nsmbu.soft_reload(inplace=True)
    nsmbu.wait_frames(20)
    standing()
    nsmbu.screenshot(str(SHOT_DIR / "04-archive-reload.png"))
    stand_on_edit("05-archive-stand")
    goomba = nsmbu.find_profile(467)
    if goomba is None:
        fail("archive reload lost the Goomba")
    print(f"archive_goomba={goomba}", flush=True)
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
