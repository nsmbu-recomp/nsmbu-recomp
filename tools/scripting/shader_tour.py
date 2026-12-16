"""Record entrance shaders for each story course, in one debug game.

    NSMBU_SHADER_RECORD=/tmp/nsmbu-shader-tour/record.bin \
        python tools/scripting/shader_tour.py

The game reads NSMBU_SHADER_RECORD. Leave NSMBU_HEADSTART, NSMBU_SHADER_WARM,
and NSMBU_BG_SHADERS unset. The script exits when one of those is set.

SHADER_TOUR_LIMIT=2 stops after two courses. A full refresh leaves it unset.
SHADER_TOUR_FROM=1-46 starts at that pack. A recording that stops the game is
kept, and the script opens the game again at that pack. Delete the parts
directory next to the recording before a fresh full run.

Refresh steps: docs/developer/shader-tour.md
"""
import json
import os
import shutil
import sys
import time

import nsmbu

SESSION = "shadertour"
session = nsmbu.session(SESSION)
SIT_S = 5
MAP_SIT_S = 5


def story_pack(name):
    """True when goto accepts this pack. World is one digit, 1 through 9."""
    if len(name) < 3 or name[0] < "1" or name[0] > "9" or name[1] != "-":
        return False
    rest = name[2:]
    if not rest.isdigit():
        return False
    course = int(rest)
    return 1 <= course <= 256


def story_packs(folder):
    names = []
    for name in os.listdir(folder):
        if not name.endswith(".szs"):
            continue
        pack = name[:-4]
        if story_pack(pack):
            names.append(pack)
    names.sort(key=lambda pack: (int(pack.split("-", 1)[0]), int(pack.split("-", 1)[1])))
    return names


def repo_root():
    cwd = os.getcwd()
    if os.path.isdir(os.path.join(cwd, "tools", "lib")):
        return cwd
    raise SystemExit("run this from the repo root")


def course_folder():
    lib = os.path.join(repo_root(), "tools", "lib")
    if lib not in sys.path:
        sys.path.insert(0, lib)
    import game_versions
    game = game_versions.active_dir()
    folder = os.path.join(game, "content", "Common", "course_res_pack")
    if not os.path.isdir(folder):
        raise SystemExit("course folder missing: {}".format(folder))
    return folder


def log(line):
    text = time.strftime("%H:%M:%S") + " " + str(line)
    print(text, flush=True)
    path = os.environ.get("SHADER_TOUR_LOG")
    if not path:
        return
    with open(path, "a", encoding="utf-8") as handle:
        handle.write(text + "\n")


def write_progress(payload):
    path = os.environ.get("SHADER_TOUR_PROGRESS")
    if not path:
        return
    tmp = path + ".tmp"
    with open(tmp, "w", encoding="utf-8") as handle:
        json.dump(payload, handle)
    os.replace(tmp, path)


def refuse_env():
    record = os.environ.get("NSMBU_SHADER_RECORD", "")
    if not record or record == "0":
        raise SystemExit("Set NSMBU_SHADER_RECORD to a path outside the repo")
    if os.environ.get("NSMBU_SHADER_WARM"):
        raise SystemExit("Unset NSMBU_SHADER_WARM before this recording")
    head = os.environ.get("NSMBU_HEADSTART", "")
    if head and head != "0":
        raise SystemExit("Unset NSMBU_HEADSTART before this recording")
    if os.environ.get("NSMBU_BG_SHADERS"):
        raise SystemExit("Unset NSMBU_BG_SHADERS before this recording")
    os.makedirs(os.path.dirname(os.path.abspath(record)) or ".", exist_ok=True)
    return os.path.abspath(record)


def call_status():
    last = None
    for _ in range(8):
        try:
            return session.status()
        except nsmbu.GameError as exc:
            last = exc
            time.sleep(0.4)
    raise nsmbu.GameError("status failed: {}".format(last))


def poll(timeout, label, pred):
    deadline = time.time() + timeout
    last = None
    last_print = 0.0
    while time.time() < deadline:
        last = call_status()
        now = time.time()
        if now - last_print > 2.0:
            log("{} {}".format(label, last))
            last_print = now
        if pred(last):
            return last
        time.sleep(0.2)
    log("{} timeout {}".format(label, last))
    return None


def sit(seconds):
    end = time.time() + seconds
    last = call_status()
    while time.time() < end:
        time.sleep(0.5)
        last = call_status()
    return last


def reach_map():
    """Confirm the save until the world map is the scene. Early A presses are dropped."""
    log("open")
    print(session.open(), flush=True)
    presses = 0
    deadline = time.time() + 150
    last_print = 0.0
    while time.time() < deadline:
        st = call_status()
        scene = st.scene or ""
        now = time.time()
        if now - last_print > 2.0:
            log("boot {}".format(st))
            last_print = now
        if scene == "Map":
            sit(MAP_SIT_S)
            return st
        if scene in ("FileSelect", "CourseSelect", "SaveSelect") and presses < 20:
            session.press("A", frames=20)
            presses += 1
            log("menu A {} {}".format(presses, scene))
            time.sleep(0.5)
            continue
        time.sleep(0.3)
    return None


def enter_pack(pack):
    """goto enters the pack. The scene name can stay Map while that course is on screen."""
    deadline = time.time() + 120
    while time.time() < deadline:
        try:
            session.goto(pack)
        except nsmbu.GameError as exc:
            text = str(exc)
            log("goto {} {}".format(pack, text))
            if "leaving course" in text or "busy" in text:
                time.sleep(0.4)
                continue
            if "not open" in text or "Connection refused" in text or "did not answer" in text:
                raise
            return text
        arrived = poll(60, pack, lambda row, pack=pack: row.pack == pack)
        if arrived:
            sit(SIT_S)
            return None
    return "timeout"


def parts_dir(record):
    return os.path.join(os.path.dirname(os.path.abspath(record)), "parts")


def list_parts(record):
    folder = parts_dir(record)
    if not os.path.isdir(folder):
        return []
    names = sorted(name for name in os.listdir(folder) if name.endswith(".bin"))
    return [os.path.join(folder, name) for name in names]


def save_part(record):
    if not os.path.isfile(record) or os.path.getsize(record) == 0:
        return None
    folder = parts_dir(record)
    os.makedirs(folder, exist_ok=True)
    path = os.path.join(folder, "part-{:03d}.bin".format(len(list_parts(record))))
    shutil.copy2(record, path)
    log("kept {}".format(path))
    return path


def shaderprep():
    lib = os.path.join(repo_root(), "tools", "shader")
    if lib not in sys.path:
        sys.path.insert(0, lib)
    import shaderprep as tool
    return tool


def merge_records(paths, dest):
    """Join recording pieces. Pipeline indices point at the joined shader list."""
    tool = shaderprep()
    no_link = 0xFFFFFFFF
    merged = []
    pipes = []
    seen_pipe = set()
    by_ident = {}

    def ident_of(shaders, index, seen):
        if index == no_link or index in seen or index >= len(shaders):
            return None
        seen.add(index)
        vertex, linked, code, attrs, regs = shaders[index]
        link = None if linked == no_link else ident_of(shaders, linked, seen)
        attr_key = tuple(tuple(attr) for attr in attrs)
        reg_key = tuple(tuple(reg) for reg in regs)
        return (vertex, code, attr_key, reg_key, link)

    for path in paths:
        shaders = []
        local_pipes = []
        for kind, raw in tool.read_records(path):
            if kind == tool.REC_VK_SHADER:
                shaders.append(tool.decode_vk_shader(raw))
            elif kind == tool.REC_VK_PIPE:
                local_pipes.append(tool.decode_vk_pipe(raw))
        idents = [ident_of(shaders, index, set()) for index in range(len(shaders))]
        local = {}

        def place(index, shaders=shaders, idents=idents, local=local):
            if index == no_link or index >= len(shaders):
                return no_link
            if index in local:
                return local[index]
            found = by_ident.get(idents[index])
            if found is not None:
                local[index] = found
                return found
            vertex, linked, code, attrs, regs = shaders[index]
            new_linked = no_link if linked == no_link else place(linked)
            new_index = len(merged)
            merged.append((vertex, new_linked, code, attrs, regs))
            by_ident[idents[index]] = new_index
            local[index] = new_index
            return new_index

        for index in range(len(shaders)):
            place(index)
        for vs, ps, topology, color_fmt, color_kind, depth_fmt, depth_flags, regs in local_pipes:
            if vs not in local or ps not in local:
                continue
            pipe = (local[vs], local[ps], topology, tuple(color_fmt), tuple(color_kind),
                    depth_fmt, depth_flags, tuple(tuple(reg) for reg in regs))
            if pipe in seen_pipe:
                continue
            seen_pipe.add(pipe)
            pipes.append(pipe)

    tmp = dest + ".merge"
    with open(tmp, "wb") as handle:
        for vertex, linked, code, attrs, regs in merged:
            tool.write_record(handle, tool.REC_VK_SHADER, tool.encode_vk_shader(
                vertex, linked, code, attrs, regs))
        for vs, ps, topology, color_fmt, color_kind, depth_fmt, depth_flags, regs in pipes:
            tool.write_record(handle, tool.REC_VK_PIPE, tool.encode_vk_pipe(
                vs, ps, topology, color_fmt, color_kind, depth_fmt, depth_flags, regs))
    os.replace(tmp, dest)
    log("joined {} pieces -> {} states {} pipelines".format(len(paths), len(merged), len(pipes)))


def read_progress():
    path = os.environ.get("SHADER_TOUR_PROGRESS")
    if not path or not os.path.isfile(path):
        return {}
    with open(path, encoding="utf-8") as handle:
        return json.load(handle)


def run(start):
    record = refuse_env()
    packs = story_packs(course_folder())
    if start:
        if start not in packs:
            raise RuntimeError("unknown pack {}".format(start))
        packs = packs[packs.index(start):]
    limit = os.environ.get("SHADER_TOUR_LIMIT", "")
    if limit:
        packs = packs[: int(limit)]
    if not packs:
        raise RuntimeError("no story packs")
    log("packs {}".format(len(packs)))
    write_progress({"phase": "boot", "done": 0, "total": len(packs), "record": record})
    if reach_map() is None:
        raise RuntimeError("world map did not open")
    failed = []
    for index, pack in enumerate(packs, start=1):
        write_progress({
            "phase": "course",
            "pack": pack,
            "done": index - 1,
            "total": len(packs),
            "failed": failed,
            "record": record,
        })
        log("enter {}/{} {}".format(index, len(packs), pack))
        why = enter_pack(pack)
        if why:
            failed.append({"pack": pack, "why": why})
            log("miss {} {}".format(pack, why))
        else:
            log("saw {}/{} {}".format(index, len(packs), pack))
    write_progress({
        "phase": "done",
        "done": len(packs),
        "total": len(packs),
        "failed": failed,
        "record": record,
    })
    log("slice done courses={} failed={}".format(len(packs), len(failed)))
    return failed


def next_pack(pack):
    packs = story_packs(course_folder())
    if pack not in packs:
        return None
    index = packs.index(pack) + 1
    if index >= len(packs):
        return None
    return packs[index]


def join_parts(record, kept):
    if not kept:
        return
    path = save_part(record)
    if path and path not in kept:
        kept.append(path)
    merge_records(kept, record)


def main():
    start = os.environ.get("SHADER_TOUR_FROM", "")
    record = refuse_env()
    kept = list_parts(record) if start else []
    attempts = {}
    skipped = []
    boots = 0
    try:
        while True:
            boots += 1
            if boots > 40:
                join_parts(record, kept)
                log("tour failed restarts")
                raise SystemExit("too many restarts")
            try:
                run(start)
                break
            except Exception as exc:
                log("game stopped {}".format(exc))
                try:
                    session.close()
                except Exception as close_exc:
                    log("close: {}".format(close_exc))
                path = save_part(record)
                if path and path not in kept:
                    kept.append(path)
                progress = read_progress()
                if progress.get("phase") == "boot" or not progress.get("pack"):
                    attempts["boot"] = attempts.get("boot", 0) + 1
                    if attempts["boot"] >= 2:
                        join_parts(record, kept)
                        log("tour failed")
                        raise
                    log("resume boot")
                    time.sleep(2)
                    continue
                pack = progress.get("pack")
                attempts[pack] = attempts.get(pack, 0) + 1
                if attempts[pack] >= 2:
                    skipped.append(pack)
                    log("skip {}".format(pack))
                    start = next_pack(pack)
                    if not start:
                        break
                else:
                    start = pack
                    log("resume {}".format(start))
                time.sleep(2)
        try:
            session.close()
        except Exception as exc:
            log("close: {}".format(exc))
        join_parts(record, kept)
        log("tour done skipped={} record={}".format(",".join(skipped) if skipped else "0", record))
    finally:
        try:
            session.close()
        except Exception as exc:
            log("close: {}".format(exc))


if __name__ == "__main__":
    main()
