#!/usr/bin/env python3
"""Extract the game's GX2 shaders and build a shader "head start" for the runtime cache.

Usage:
  shaderprep.py scan     [--game DIR]                           list containers and shader counts
  shaderprep.py coverage RUNTIME_CACHE                           runtime programs found in the game files
  shaderprep.py template RUNTIME_CACHE [OUT] [--merge T]         distill your recorded runtime cache into the
                                                                 state template (default OUT:
                                                                 game/shadercache/template.bin);
                                                                 --merge keeps what template T already has
  shaderprep.py build    [OUT] [--template T] [--max N]          head start from the game files + template
                         [--no-pipelines]                        (default OUT: game/shadercache/headstart.bin)
  shaderprep.py vtemplate RECORDING OUT                         code-free NSHT0001 from a Vulkan recording
  shaderprep.py vbuild OUT --template T [--game DIR] [--max N]  Vulkan head start; omitted --max means 0

Where the shaders are (NSMBU, USA):
  - SHARCFB archives ("BAHS" = byte-swapped "SHAB", AGL binary shader archive, version 9, little-endian
    header): standalone in content/Common/Shaders/{Prim,particle,render_buffer}/*.sharcfb, inside the AGL
    resource SARCs (content/Cafe/Common/agl_resource_cafe*.sarc) and inside many Yaz0-compressed SARC
    archives (*.szs, and the *.pack SARCs that bundle szs files) - e.g. model.sharcfb (8976 shaders),
    agl_technique_{pfx,lght,shdw}.sharcfb, wii_pipeline.sharcfb and per-stage archives (zl, pz, vf_*...).
    About 30,000 distinct shaders in total.
  - SHARCFB layout (kinnay/Nintendo-File-Formats documents v8; v9 matches for what we use):
      header: magic, version, filesize, endianness, 0, name length, name
      binary section: section size, count, then entries {entry size, type (0 VS, 1 PS, 2 GS), unknown,
        data size, data[]}. The data is the GX2VertexShader / GX2PixelShader structure stored
        little-endian, pointers as offsets from the start of the data. The microcode is stored
        byte-for-byte as the game later hands it to the GPU.
      program section: named programs referencing binaries (variations = macro combinations).
  - GX2VertexShader: 52 register words (0x00..0xCC), shader size @0xD0, shader offset @0xD4.
    GX2PixelShader: 41 register words (0x00..0xA0), shader size @0xA4, shader offset @0xA8.
  - .gsh (GFX2) files only hold the AGL primitive renderer's few shaders; not used by this tool.

The head start is written in the runtime's recipe format (runtime/src/gfx/metal/metal_draw.mm, cache_write):
records of {u32 type, u32 raw size, u32 compressed size, zlib(raw)}; a shader record is
{u32 vertex, u32 size, u32 fsSize, u32 nregs, microcode, fetch microcode, (u32 reg, u32 value) * nregs};
a pipeline record is the runtime's PipelineRecipe struct as is (u64 vsKey, psKey, fsKey, render target
formats, blend state, vertex strides; 168 bytes).

Register state can't be derived from the archives alone (it depends on render targets, vertex layouts,
textures...). The template (default: game/shadercache/template.bin) holds the states recorded in your
own play sessions: for each program a hash of its microcode and the register states it was translated
with, the vertex fetch shaders (tiny attribute-layout descriptors) and the pipeline recipes recorded in
those sessions. It is derived from the game, so it is not part of this repository; make it from your
own runtime cache after playing for a while (the further you get, the more it covers):
  shaderprep.py template ~/Library/Caches/nsmbu/shaders.bin
  shaderprep.py build
`build` then writes:
  - type 1 records: programs from the template with their recorded states ("known"); the runtime
    replays these at startup (runtime/src/gfx/metal/shader_headstart.mm)
  - type 2 records: the template's pipeline recipes. They name their shaders by the runtime's shader
    keys (a hash of the microcode, the translation-relevant registers and the fetch shader), which the
    known records reproduce exactly since they carry the recorded register state; the runtime builds
    them in the background once those shaders are compiled and drops recipes whose shaders it lacks
  - type 3 records: every other archive program with up to --max states recorded for programs of the
    same family (identical shader register block). Speculative; only `nsmbu --warm-shaders` uses them,
    compiling everything once so the macOS Metal shader cache already has the code later.
"""
import collections
import ctypes
import glob
import os
import struct
import subprocess
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
TEMPLATE = os.path.join(ROOT, "game", "shadercache", "template.bin")

REC_SHADER, REC_PIPELINE, REC_SPECULATIVE = 1, 2, 3
REC_VK_SHADER, REC_VK_PIPE = 11, 12
NSHT_MAGIC = b"NSHT0001"
ATTR_N = 14
VS, PS, GS = 0, 1, 2

_yaz0 = None

def yaz0(b):
    global _yaz0
    if _yaz0 is None:
        lib = os.path.join(ROOT, "build", "libyaz0.dylib")
        if not os.path.exists(lib):
            os.makedirs(os.path.dirname(lib), exist_ok=True)
            subprocess.check_call(["clang", "-O2", "-shared", "-o", lib, os.path.join(HERE, "yaz0.c")])
        _yaz0 = ctypes.CDLL(lib)
        _yaz0.yaz0_decompress.restype = ctypes.c_long
    n = struct.unpack_from(">I", b, 4)[0]
    out = ctypes.create_string_buffer(n)
    r = _yaz0.yaz0_decompress(b, len(b), out, n)
    return out.raw[:r] if r >= 0 else b""

def sarc(b):
    e = ">" if b[6:8] == b"\xfe\xff" else "<"
    hl = struct.unpack_from(e + "H", b, 4)[0]
    doff = struct.unpack_from(e + "I", b, 0xC)[0]
    n = struct.unpack_from(e + "H", b, hl + 6)[0]
    sfnt = hl + 12 + 16 * n
    for i in range(n):
        h, attr, s, t = struct.unpack_from(e + "IIII", b, hl + 12 + 16 * i)
        name = "%08x" % h
        if attr & 0x01000000:
            off = sfnt + 8 + (attr & 0xFFFF) * 4
            name = b[off:b.index(b"\0", off)].decode(errors="replace")
        yield name, b[doff + s:doff + t]

def walk(b, path):
    """yield (path, bytes) for every file inside Yaz0/SARC nesting"""
    if b[:4] == b"Yaz0":
        yield from walk(yaz0(b), path)
    elif b[:4] == b"SARC":
        for n, f in sarc(b):
            yield from walk(f, path + "/" + n)
    else:
        yield path, b

def sharcfb_shaders(b):
    """yield (type, register words, microcode) for every vertex/pixel shader binary"""
    if len(b) < 0x20 or b[:4] != b"BAHS":
        return
    def u(buf, off):
        if off < 0 or off + 4 > len(buf):
            return None
        return struct.unpack_from("<I", buf, off)[0]
    name_len = u(b, 0x14)
    if name_len is None:
        return
    o = 0x18 + name_len
    count = u(b, o + 4)
    if count is None or count > 100000:
        return
    p = o + 8
    for _ in range(count):
        size, typ, dsz = u(b, p), u(b, p + 4), u(b, p + 12)
        if None in (size, typ, dsz) or size < 16 or p + size > len(b) or dsz > size - 16:
            return
        data = b[p + 16:p + 16 + dsz]
        p += size
        w = lambda off: struct.unpack_from("<I", data, off)[0]
        if typ == VS and len(data) >= 0xDC:
            nregs, sz_off, ptr_off = 52, 0xD0, 0xD4
        elif typ == PS and len(data) >= 0xAC:
            nregs, sz_off, ptr_off = 41, 0xA4, 0xA8
        else:
            continue
        size_c, ptr = w(sz_off), w(ptr_off)
        if ptr + size_c > len(data):
            continue
        yield typ, [w(4 * i) for i in range(nregs)], data[ptr:ptr + size_c]

def game_shaders(game):
    """all distinct (type, microcode) -> (register words, container path)"""
    out = {}
    for f in sorted(glob.glob(os.path.join(game, "**", "*"), recursive=True)):
        if not (os.path.isfile(f) and f.endswith((".szs", ".pack", ".sarc", ".sharcfb"))):
            continue
        for path, b in walk(open(f, "rb").read(), os.path.relpath(f, game)):
            for typ, regs, code in sharcfb_shaders(b):
                out.setdefault((typ, code), (regs, path))
    return out

def read_records(path):
    d = open(path, "rb").read()
    o = 0
    while o + 12 <= len(d):
        t, raw, comp = struct.unpack_from("<III", d, o)
        o += 12
        if o + comp > len(d):
            break
        yield t, zlib.decompress(d[o:o + comp])
        o += comp

def parse_shader_record(r):
    vertex, size, fs_size, n = struct.unpack_from("<IIII", r, 0)
    o = 16
    code = bytes(r[o:o + size])
    o += size
    fs = bytes(r[o:o + fs_size])
    o += fs_size
    regs = [struct.unpack_from("<II", r, o + 8 * i) for i in range(n)]
    return vertex, code, fs, regs

def write_record(f, t, raw):
    comp = zlib.compress(raw, 6)
    f.write(struct.pack("<III", t, len(raw), len(comp)))
    f.write(comp)

def shader_record(vertex, code, fs, regs):
    raw = struct.pack("<IIII", vertex, len(code), len(fs), len(regs)) + code + fs
    raw += b"".join(struct.pack("<II", r, v) for r, v in regs)
    return raw

def prog_hash(code):
    h = 0xCBF29CE484222325
    for i in range(0, len(code), 8):
        h = ((h ^ int.from_bytes(code[i:i + 8].ljust(8, b"\0"), "little")) * 0x100000001B3) & 0xFFFFFFFFFFFFFFFF
    return h ^ len(code)

mmSQ_PGM_START_PS, mmSQ_PGM_RESOURCES_PS = 0xA210, 0xA214
mmSQ_PGM_START_VS, mmSQ_PGM_RESOURCES_VS, mmSQ_PGM_START_FS = 0xA216, 0xA21A, 0xA225
POINTER_REGS = (mmSQ_PGM_START_PS, mmSQ_PGM_START_VS, mmSQ_PGM_START_FS)
mmVGT_PRIMITIVEID_EN, mmSPI_VS_OUT_CONFIG, mmPA_CL_VS_OUT_CNTL = 0xA2A1, 0xA1B1, 0xA207
mmSPI_VS_OUT_ID_0, mmSQ_VTX_SEMANTIC_0, mmSQ_VTX_SEMANTIC_CLEAR = 0xA185, 0xA0E0, 0xA238
mmSPI_PS_IN_CONTROL_0, mmSPI_PS_INPUT_CNTL_0 = 0xA1B3, 0xA191
mmCB_SHADER_MASK, mmCB_SHADER_CONTROL, mmDB_SHADER_CONTROL, mmSPI_INPUT_Z = 0xA08F, 0xA1E8, 0xA203, 0xA1B6

def own_block(vertex, w):
    """register -> value pairs a shader structure sets (w = structure register words)"""
    r = {}
    if vertex:
        r[mmSQ_PGM_RESOURCES_VS] = w[0x00 // 4]
        r[mmVGT_PRIMITIVEID_EN] = w[0x04 // 4]
        r[mmSPI_VS_OUT_CONFIG] = w[0x08 // 4]
        r[mmPA_CL_VS_OUT_CNTL] = w[0x38 // 4]
        for i in range(min(w[0x0C // 4], 10)):
            r[mmSPI_VS_OUT_ID_0 + i] = w[0x10 // 4 + i]
        nsem = min(w[0x40 // 4], 32)
        if nsem:
            r[mmSQ_VTX_SEMANTIC_CLEAR] = 0xFFFFFFFF
            for i in range(nsem):
                r[mmSQ_VTX_SEMANTIC_0 + i] = w[0x44 // 4 + i]
    else:
        r[mmSQ_PGM_RESOURCES_PS] = w[0]
        r[mmSPI_PS_IN_CONTROL_0] = w[2]
        r[mmSPI_PS_IN_CONTROL_0 + 1] = w[3]
        for i in range(min(w[4], 0x20)):
            r[mmSPI_PS_INPUT_CNTL_0 + i] = w[5 + i]
        r[mmCB_SHADER_MASK] = w[37]
        r[mmCB_SHADER_CONTROL] = w[38]
        r[mmDB_SHADER_CONTROL] = w[39]
        r[mmSPI_INPUT_Z] = w[40]
    return r

def cmd_template(cache, out, merge=None):
    """'WWHT' + zlib( u32 nfetch, {u32 len, bytes}*, u32 nstates,
                      {u64 program hash, u32 vertex, i32 fetch index, u32 nregs, (u32 reg, u32 value)*}*,
                      u32 npipelines, {u32 len, pipeline recipe}* )"""
    fetch = {}
    entries = collections.OrderedDict()
    pipelines = collections.OrderedDict()
    if merge:
        old_states, old_pipelines = read_template(merge)
        for h, vertex, fs, regs in old_states:
            fi = fetch.setdefault(fs, len(fetch)) if fs else -1
            entries.setdefault((h, vertex, fi, tuple(regs)), None)
        pipelines.update((p, None) for p in old_pipelines)
    drop = (mmSQ_PGM_START_VS, mmSQ_PGM_START_PS, mmSQ_PGM_START_FS)
    for t, r in read_records(cache):
        if t == REC_PIPELINE:
            pipelines.setdefault(bytes(r), None)
            continue
        if t != REC_SHADER:
            continue
        vertex, code, fs, regs = parse_shader_record(r)
        fi = fetch.setdefault(fs, len(fetch)) if fs else -1
        regs = tuple((a, v) for a, v in regs if a not in drop)
        entries.setdefault((prog_hash(code), vertex, fi, regs), None)
    raw = bytearray(struct.pack("<I", len(fetch)))
    for fs, _ in sorted(fetch.items(), key=lambda x: x[1]):
        raw += struct.pack("<I", len(fs)) + fs
    raw += struct.pack("<I", len(entries))
    for (h, vertex, fi, regs) in entries:
        raw += struct.pack("<QIiI", h, vertex, fi, len(regs))
        raw += b"".join(struct.pack("<II", a, v) for a, v in regs)
    raw += struct.pack("<I", len(pipelines))
    for p in pipelines:
        raw += struct.pack("<I", len(p)) + p
    data = b"WWHT" + zlib.compress(bytes(raw), 9)
    os.makedirs(os.path.dirname(out) or ".", exist_ok=True)
    open(out, "wb").write(data)
    print("template: %d states, %d fetch shaders, %d pipelines, %d bytes -> %s" %
          (len(entries), len(fetch), len(pipelines), len(data), out))

def read_template(path):
    if not os.path.isfile(path):
        sys.exit("no state template at %s\n"
                 "make one from your own runtime cache after playing for a while:\n"
                 "  recomp/shader/shaderprep.py template ~/Library/Caches/nsmbu/shaders.bin" % path)
    d = open(path, "rb").read()
    if d[:4] != b"WWHT":
        sys.exit("not a template: " + path)
    raw = zlib.decompress(d[4:])
    o = 4
    fetch = []
    for _ in range(struct.unpack_from("<I", raw, 0)[0]):
        ln = struct.unpack_from("<I", raw, o)[0]
        fetch.append(raw[o + 4:o + 4 + ln])
        o += 4 + ln
    n = struct.unpack_from("<I", raw, o)[0]
    o += 4
    states = []
    for _ in range(n):
        h, vertex, fi, nr = struct.unpack_from("<QIiI", raw, o)
        o += 20
        regs = [struct.unpack_from("<II", raw, o + 8 * i) for i in range(nr)]
        o += 8 * nr
        states.append((h, vertex, fetch[fi] if fi >= 0 else b"", regs))
    pipelines = []
    if o + 4 <= len(raw):
        n = struct.unpack_from("<I", raw, o)[0]
        o += 4
        for _ in range(n):
            ln = struct.unpack_from("<I", raw, o)[0]
            pipelines.append(raw[o + 4:o + 4 + ln])
            o += 4 + ln
    return states, pipelines

def cmd_scan(game):
    shaders = game_shaders(game)
    per = collections.Counter(p.split("/")[0] + "/" + os.path.basename(p) for (_, (_, p)) in shaders.items())
    kinds = collections.Counter(t for t, _ in shaders)
    print("distinct shaders: %d (VS %d, PS %d)" % (len(shaders), kinds[VS], kinds[PS]))
    for k, v in per.most_common(20):
        print("%6d  %s" % (v, k))

def parse_vk_shader_code(raw):
    if len(raw) < 20:
        return None
    vertex, _linked, size, _nattr, _nregs = struct.unpack_from("<IIIII", raw, 0)
    if 20 + size > len(raw):
        return None
    return vertex, bytes(raw[20:20 + size])

def cmd_coverage(game, cache):
    shaders = game_shaders(game)
    progs = set()
    for t, r in read_records(cache):
        if t in (REC_SHADER, REC_SPECULATIVE):
            vertex, code, fs, regs = parse_shader_record(r)
            progs.add((VS if vertex else PS, code))
        elif t == REC_VK_SHADER:
            parsed = parse_vk_shader_code(r)
            if parsed and parsed[1]:
                progs.add((VS if parsed[0] else PS, parsed[1]))
    have = sum(1 for k in progs if k in shaders)
    print("programs: %d, found in archives: %d (%.1f%%)" % (len(progs), have, 100.0 * have / max(len(progs), 1)))
    missing = [k for k in progs if k not in shaders]
    print("missing by type:", dict(collections.Counter("VS" if t == VS else "PS" for t, _ in missing)))

def cmd_build(game, out, template, limit, with_pipelines=True):
    states, pipelines = read_template(template)
    shaders = game_shaders(game)
    if not with_pipelines:
        pipelines = []
    by_hash = collections.defaultdict(list)
    for h, vertex, fs, regs in states:
        by_hash[(h, bool(vertex))].append((fs, regs))

    blocks = {}
    for (typ, code), (w, path) in shaders.items():
        blocks.setdefault((typ == VS, tuple(sorted(own_block(typ == VS, w)))), None)
    by_family = collections.defaultdict(list)
    for h, vertex, fs, regs in states:
        regmap = dict(regs)
        for (tv, regset) in blocks:
            if tv == bool(vertex):
                by_family[(tv, tuple((a, regmap.get(a, 0)) for a in regset))].append((fs, regs))
    pgm = {True: mmSQ_PGM_START_VS, False: mmSQ_PGM_START_PS}
    known = spec = 0
    os.makedirs(os.path.dirname(out) or ".", exist_ok=True)
    with open(out, "wb") as f:
        for (typ, code), (w, path) in shaders.items():
            vertex = typ == VS
            for fs, regs in by_hash.get((prog_hash(code), vertex), []):
                r = dict(regs)
                r[pgm[vertex] + 1] = len(code) >> 3
                write_record(f, REC_SHADER, shader_record(1 if vertex else 0, code, fs, sorted(r.items())))
                known += 1
        for p in pipelines:
            write_record(f, REC_PIPELINE, p)
        for (typ, code), (w, path) in shaders.items():
            vertex = typ == VS
            if (prog_hash(code), vertex) in by_hash:
                continue
            blk = own_block(vertex, w)
            for fs, regs in by_family.get((vertex, tuple(sorted(blk.items()))), [])[:limit]:
                r = dict(regs)
                r.update(blk)
                r[pgm[vertex] + 1] = len(code) >> 3
                write_record(f, REC_SPECULATIVE, shader_record(1 if vertex else 0, code, fs, sorted(r.items())))
                spec += 1
    print("archive shaders %d; known records %d; pipeline records %d; speculative records %d -> %s (%d bytes)" %
          (len(shaders), known, len(pipelines), spec, out, os.path.getsize(out)))

def strip_pointers(regs):
    return [(a, v) for a, v in regs if a not in POINTER_REGS]

def encode_vk_shader(vertex, linked, code, attrs, regs):
    regs = strip_pointers(regs)
    raw = struct.pack("<IIIII", 1 if vertex else 0, linked & 0xFFFFFFFF, len(code), len(attrs), len(regs))
    raw += bytes(code)
    for attr in attrs:
        if len(attr) != ATTR_N:
            raise ValueError("attribute width")
        raw += struct.pack("<" + "i" * ATTR_N, *attr)
    for addr, value in regs:
        raw += struct.pack("<II", addr & 0xFFFFFFFF, value & 0xFFFFFFFF)
    return raw

def decode_vk_shader(raw):
    if len(raw) < 20:
        raise ValueError("short shader record")
    vertex, linked, size, nattr, nregs = struct.unpack_from("<IIIII", raw, 0)
    if nattr > 64 or nregs > 16384 or size > 1024 * 1024:
        raise ValueError("shader record limits")
    o = 20
    if o + size > len(raw):
        raise ValueError("short shader code")
    code = bytes(raw[o:o + size])
    o += size
    attrs = []
    for _ in range(nattr):
        if o + 4 * ATTR_N > len(raw):
            raise ValueError("short shader attributes")
        attrs.append(struct.unpack_from("<" + "i" * ATTR_N, raw, o))
        o += 4 * ATTR_N
    regs = []
    for _ in range(nregs):
        if o + 8 > len(raw):
            raise ValueError("short shader registers")
        regs.append(struct.unpack_from("<II", raw, o))
        o += 8
    if o != len(raw):
        raise ValueError("shader record length")
    return vertex, linked, code, attrs, regs

def encode_vk_pipe(vs, ps, topology, color_fmt, color_kind, depth_fmt, depth_flags, regs):
    regs = strip_pointers(regs)
    if len(color_fmt) != 8 or len(color_kind) != 8:
        raise ValueError("pipeline colors")
    raw = struct.pack("<III", vs, ps, topology)
    raw += struct.pack("<8I", *[v & 0xFFFFFFFF for v in color_fmt])
    raw += struct.pack("<8I", *[v & 0xFFFFFFFF for v in color_kind])
    raw += struct.pack("<III", depth_fmt & 0xFFFFFFFF, depth_flags & 0xFFFFFFFF, len(regs))
    for addr, value in regs:
        raw += struct.pack("<II", addr & 0xFFFFFFFF, value & 0xFFFFFFFF)
    return raw

def take_vk_pipe(raw, o):
    if o + 88 > len(raw):
        raise ValueError("short pipeline record")
    vs, ps, topology = struct.unpack_from("<III", raw, o)
    color_fmt = struct.unpack_from("<8I", raw, o + 12)
    color_kind = struct.unpack_from("<8I", raw, o + 44)
    depth_fmt, depth_flags, nregs = struct.unpack_from("<III", raw, o + 76)
    if nregs > 16384:
        raise ValueError("pipeline register count")
    o += 88
    regs = []
    for _ in range(nregs):
        if o + 8 > len(raw):
            raise ValueError("short pipeline registers")
        regs.append(struct.unpack_from("<II", raw, o))
        o += 8
    pipe = {"vs": vs, "ps": ps, "topology": topology, "color_fmt": color_fmt, "color_kind": color_kind,
            "depth_fmt": depth_fmt, "depth_flags": depth_flags, "regs": regs}
    return pipe, o

def decode_vk_pipe(raw):
    pipe, end = take_vk_pipe(raw, 0)
    if end != len(raw):
        raise ValueError("pipeline record length")
    return (pipe["vs"], pipe["ps"], pipe["topology"], pipe["color_fmt"], pipe["color_kind"],
            pipe["depth_fmt"], pipe["depth_flags"], pipe["regs"])

def pack_nsht(states, pipes):
    raw = bytearray(struct.pack("<II", 1, len(states)))
    for state in states:
        attrs = state["attrs"]
        regs = strip_pointers(state["regs"])
        raw += struct.pack("<QIII", state["hash"] & 0xFFFFFFFFFFFFFFFF, state["vertex"] & 0xFFFFFFFF,
                           state["linked"] & 0xFFFFFFFF, len(attrs))
        for attr in attrs:
            raw += struct.pack("<14i", *attr)
        raw += struct.pack("<I", len(regs))
        for addr, value in regs:
            raw += struct.pack("<II", addr & 0xFFFFFFFF, value & 0xFFFFFFFF)
    raw += struct.pack("<I", len(pipes))
    for pipe in pipes:
        raw += encode_vk_pipe(pipe["vs"], pipe["ps"], pipe["topology"], pipe["color_fmt"], pipe["color_kind"],
                              pipe["depth_fmt"], pipe["depth_flags"], pipe["regs"])
    return NSHT_MAGIC + zlib.compress(bytes(raw), 9)

def unpack_nsht(data):
    if len(data) < 8 or data[:8] != NSHT_MAGIC:
        raise ValueError("not an NSHT0001 template")
    try:
        raw = zlib.decompress(data[8:])
    except zlib.error as error:
        raise ValueError("damaged course template: %s" % error)
    if len(raw) < 8:
        raise ValueError("short course template")
    version, nstates = struct.unpack_from("<II", raw, 0)
    if version != 1:
        raise ValueError("unsupported course template")
    o = 8
    states = []
    for _ in range(nstates):
        if o + 20 > len(raw):
            raise ValueError("short course state")
        digest, vertex, linked, nattr = struct.unpack_from("<QIII", raw, o)
        o += 20
        if nattr > 64:
            raise ValueError("course attribute count")
        attrs = []
        for _attr in range(nattr):
            if o + 4 * ATTR_N > len(raw):
                raise ValueError("short course attributes")
            attrs.append(struct.unpack_from("<14i", raw, o))
            o += 4 * ATTR_N
        if o + 4 > len(raw):
            raise ValueError("short course registers")
        nregs = struct.unpack_from("<I", raw, o)[0]
        o += 4
        if nregs > 16384:
            raise ValueError("course register count")
        regs = []
        for _reg in range(nregs):
            if o + 8 > len(raw):
                raise ValueError("short course registers")
            regs.append(struct.unpack_from("<II", raw, o))
            o += 8
        states.append({"hash": digest, "vertex": vertex, "linked": linked, "attrs": attrs, "regs": regs})
    if o + 4 > len(raw):
        raise ValueError("short course pipelines")
    npipes = struct.unpack_from("<I", raw, o)[0]
    o += 4
    pipes = []
    for _ in range(npipes):
        pipe, o = take_vk_pipe(raw, o)
        pipes.append(pipe)
    if o != len(raw):
        raise ValueError("course template length")
    return states, pipes

def cmd_vtemplate(cache, out):
    states, pipes = [], []
    for kind, raw in read_records(cache):
        if kind == REC_VK_SHADER:
            vertex, linked, code, attrs, regs = decode_vk_shader(raw)
            states.append({"hash": prog_hash(code) if code else 0, "vertex": vertex, "linked": linked,
                           "attrs": attrs, "regs": strip_pointers(regs)})
        elif kind == REC_VK_PIPE:
            vs, ps, topology, color_fmt, color_kind, depth_fmt, depth_flags, regs = decode_vk_pipe(raw)
            pipes.append({"vs": vs, "ps": ps, "topology": topology, "color_fmt": color_fmt,
                          "color_kind": color_kind, "depth_fmt": depth_fmt, "depth_flags": depth_flags,
                          "regs": strip_pointers(regs)})
    os.makedirs(os.path.dirname(out) or ".", exist_ok=True)
    blob = pack_nsht(states, pipes)
    with open(out, "wb") as f:
        f.write(blob)
    print("vtemplate: %d states, %d pipelines, %d bytes -> %s" % (len(states), len(pipes), len(blob), out))

def content_root(game):
    content = os.path.join(game, "content")
    return content if os.path.isdir(content) else game

def scan_programs(game, needed):
    """(hash, vertex) -> (code, register words). Skip a length that is not a multiple of 8.
    needed is that set, or None for every program. Stop once every needed hash is found."""
    found = {}
    if needed is not None and not needed:
        return found
    root = content_root(game)
    if not os.path.isdir(root):
        return found
    for path in sorted(glob.glob(os.path.join(root, "**", "*"), recursive=True)):
        if not (os.path.isfile(path) and path.endswith((".szs", ".pack", ".sarc", ".sharcfb"))):
            continue
        with open(path, "rb") as f:
            blob = f.read()
        for _name, data in walk(blob, os.path.relpath(path, root)):
            for typ, words, code in sharcfb_shaders(data):
                if typ not in (VS, PS) or (len(code) & 7):
                    continue
                vertex = typ == VS
                key = (prog_hash(code), vertex)
                if key in found:
                    continue
                if needed is None or key in needed:
                    found[key] = (bytes(code), words)
                if needed is not None and needed.issubset(found):
                    return found
    return found

def block_in_regs(words, vertex, regs):
    regmap = dict(regs)
    return all(regmap.get(addr, 0) == value for addr, value in own_block(vertex, words).items())

def cmd_vbuild(game, out, template, limit):
    try:
        if not template or not os.path.isfile(template):
            raise ValueError("no course template at %s" % template)
        with open(template, "rb") as template_file:
            states, pipes = unpack_nsht(template_file.read())
        needed = {(state["hash"], bool(state["vertex"])) for state in states if state["hash"]}
        found = scan_programs(game, None if limit > 0 else needed)
        speculative = []
        if limit > 0:
            known = {(state["hash"], bool(state["vertex"])) for state in states}
            for (digest, vertex), (code, words) in found.items():
                if (digest, vertex) in known:
                    continue
                copies = 0
                for state in states:
                    if bool(state["vertex"]) != vertex:
                        continue
                    if not block_in_regs(words, vertex, state["regs"]):
                        continue
                    speculative.append((code, state))
                    copies += 1
                    if copies >= limit:
                        break
        os.makedirs(os.path.dirname(out) or ".", exist_ok=True)
        missing = 0
        with open(out, "wb") as f:
            for state in states:
                hit = found.get((state["hash"], bool(state["vertex"])))
                code = hit[0] if hit else b""
                if not code:
                    missing += 1
                write_record(f, REC_VK_SHADER, encode_vk_shader(
                    state["vertex"], state["linked"], code, state["attrs"], state["regs"]))
            for pipe in pipes:
                write_record(f, REC_VK_PIPE, encode_vk_pipe(
                    pipe["vs"], pipe["ps"], pipe["topology"], pipe["color_fmt"], pipe["color_kind"],
                    pipe["depth_fmt"], pipe["depth_flags"], pipe["regs"]))
            for code, state in speculative:
                write_record(f, REC_VK_SHADER, encode_vk_shader(
                    state["vertex"], state["linked"], code, state["attrs"], state["regs"]))
    except (OSError, ValueError) as error:
        print(str(error), file=sys.stderr)
        return 1
    print("vbuild: %d states, %d missing, %d pipelines, %d speculative -> %s" %
          (len(states), missing, len(pipes), len(speculative), out))
    return 0

def main():
    args = sys.argv[1:]
    opts = {"--game": os.path.join(ROOT, "game", "content"), "--max": "2", "--template": TEMPLATE, "--merge": None}
    max_given = "--max" in args
    no_pipelines = "--no-pipelines" in args
    if no_pipelines:
        args.remove("--no-pipelines")
    for k in list(opts):
        if k in args:
            i = args.index(k)
            opts[k] = args[i + 1]
            del args[i:i + 2]
    if not args:
        print(__doc__)
        return
    cmd, game = args[0], opts["--game"]
    if cmd == "scan":
        cmd_scan(game)
    elif cmd == "coverage":
        cmd_coverage(game, args[1])
    elif cmd == "template":
        cmd_template(args[1], args[2] if len(args) > 2 else TEMPLATE, opts["--merge"])
    elif cmd == "build":
        out = args[1] if len(args) > 1 else os.path.join(ROOT, "game", "shadercache", "headstart.bin")
        cmd_build(game, out, opts["--template"], int(opts["--max"]), not no_pipelines)
    elif cmd == "vtemplate":
        if len(args) < 3:
            print(__doc__)
            return
        cmd_vtemplate(args[1], args[2])
    elif cmd == "vbuild":
        if len(args) < 2:
            print(__doc__)
            return
        limit = int(opts["--max"]) if max_given else 0
        sys.exit(cmd_vbuild(game, args[1], opts["--template"], limit))
    else:
        print(__doc__)

if __name__ == "__main__":
    main()
