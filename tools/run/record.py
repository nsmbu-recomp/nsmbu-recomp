#!/usr/bin/env python3
"""Start the debug game and record pad input to a .replay file."""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
LAUNCH = os.path.join(ROOT, "tools", "run", "launch.py")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import replay

USAGE = "usage: just record NAME [course] [launch flags]"


def output_path(token):
    if os.path.isabs(token) or "/" in token or "\\" in token:
        path = os.path.abspath(token)
    else:
        path = os.path.join(ROOT, "tools", "replay", token)
    if not path.endswith(".replay"):
        path += ".replay"
    return path


def plan(argv):
    if not argv or argv[0].startswith("-"):
        sys.exit(USAGE)
    name, rest = argv[0], argv[1:]
    path = output_path(name)
    stem = os.path.splitext(os.path.basename(path))[0]
    implied = stem if replay.valid_pack(stem) else None
    launch_args, course = replay.launch_command(rest, implied)
    env = {"NSMBU_RECORD_INPUT": path}
    if course:
        env["NSMBU_RECORD_COURSE"] = course
    return launch_args, env, path


def main(argv=None):
    launch_args, env, path = plan(sys.argv[1:] if argv is None else argv)
    parent = os.path.dirname(path)
    if parent:
        os.makedirs(parent, exist_ok=True)
    print(f"recording {path}", file=sys.stderr)
    cmd = [sys.executable, LAUNCH, *launch_args]
    full = os.environ.copy()
    full.update(env)
    os.execve(sys.executable, cmd, full)


if __name__ == "__main__":
    main()
