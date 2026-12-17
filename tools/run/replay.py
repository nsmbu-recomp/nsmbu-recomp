#!/usr/bin/env python3
"""Play a course pad timeline in the debug game."""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
LAUNCH = os.path.join(ROOT, "tools", "run", "launch.py")
SCRIPTS = os.path.join(ROOT, "tools", "scripting")
sys.path.insert(0, os.path.join(ROOT, "tools", "lib"))
sys.path.insert(0, SCRIPTS)
import slot

_COURSE_EQ = re.compile(r"^course=(\S+)")
_COURSE_DIR = re.compile(r"^[#!]\s*course\s+(\S+)")


def valid_pack(pack):
    if len(pack) < 3 or pack[1] != "-" or pack[0] < "1" or pack[0] > "9":
        return False
    course = pack[2:]
    if not course.isdigit() or course[0] == "0":
        return False
    n = int(course)
    return 1 <= n <= 256


def course_from_replay(path):
    with open(path, "r", encoding="utf-8", errors="replace") as f:
        for raw in f:
            line = raw.strip()
            if not line:
                continue
            match = _COURSE_EQ.match(line) or _COURSE_DIR.match(line)
            if match:
                return match.group(1)
            if line[0].isdigit():
                break
    stem = os.path.splitext(os.path.basename(path))[0]
    if valid_pack(stem):
        return stem
    return None


def resolve_file(token):
    """Return an existing .replay path, or None when the token is not a file."""
    names = [token]
    if not os.path.isabs(token):
        names.append(os.path.join(ROOT, token))
    for name in names:
        if os.path.isfile(name):
            return os.path.abspath(name)
    return None


def resolve_catalog(token):
    """Materialize a checked-in Python timeline, or None when unknown."""
    import replays

    key = token
    if key.endswith(".replay"):
        key = os.path.splitext(os.path.basename(key))[0]
    if key not in replays.CATALOG:
        return None
    path = replays.materialize(replays.load(key))
    return path, key


def resolve_replay(token):
    """Return (path, course_hint). course_hint is set for catalog names."""
    path = resolve_file(token)
    if path is not None:
        return path, None
    catalog = resolve_catalog(token)
    if catalog is not None:
        return catalog
    sys.exit(f"missing replay {token}")


def split_tail(args):
    if "--" in args:
        i = args.index("--")
        return args[:i], args[i:]
    return list(args), []


def launch_command(args, course):
    """Arguments for launch.py. A course is a bare pack token, such as 1-1."""
    head, tail = split_tail(args)
    slot_num, pack, flags = slot.take_args(head)
    opened = None
    cmd = []
    for flag in flags:
        if flag == "--open":
            continue
        if flag.startswith("--open="):
            opened = flag.split("=", 1)[1]
            continue
        cmd.append(flag)
    chosen = pack or opened or course
    if slot_num is not None:
        cmd.append(str(slot_num))
    if chosen:
        cmd.append(chosen)
    cmd.extend(tail)
    return cmd, chosen


def parse_args(argv):
    uncapped = False
    replay = None
    rest = []
    i = 0
    while i < len(argv):
        arg = argv[i]
        if arg == "--":
            rest.extend(argv[i:])
            break
        if arg == "--uncapped":
            uncapped = True
        elif arg.startswith("-"):
            rest.append(arg)
        elif replay is None:
            replay = arg
        else:
            rest.append(arg)
        i += 1
    if replay is None:
        sys.exit("usage: just replay NAME|FILE [--uncapped]")
    return replay, uncapped, rest


def plan(argv):
    replay, uncapped, rest = parse_args(argv)
    path, catalog_course = resolve_replay(replay)
    file_course = catalog_course or course_from_replay(path)
    implied = file_course if file_course and valid_pack(file_course) else None
    launch_args, chosen = launch_command(rest, implied)
    if not chosen:
        if file_course and not valid_pack(file_course):
            sys.exit(f"course {file_course} is not a pack like 1-1")
        sys.exit(f"{path} has no course= line; pass a course such as 1-1")
    env = {"NSMBU_REPLAY_INPUT": path}
    if uncapped:
        env["NSMBU_UNCAPPED"] = "1"
    return launch_args, env


def main(argv=None):
    launch_args, env = plan(sys.argv[1:] if argv is None else argv)
    cmd = [sys.executable, LAUNCH, *launch_args]
    full = os.environ.copy()
    full.update(env)
    os.execve(sys.executable, cmd, full)


if __name__ == "__main__":
    main()
