#!/usr/bin/env python3
"""Install the nsmbu-agent command onto the user PATH."""
import argparse
import os
import stat
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
SCRIPT = os.path.join(HERE, "nsmbu_agent.py")
MARKER = "nsmbu-agent wrapper"
NAME = "nsmbu-agent"


def default_prefix():
    return os.path.join(os.path.expanduser("~"), ".local", "bin")


def wrapper_text(script):
    return (
        "#!/usr/bin/env python3\n"
        f"# {MARKER} for {ROOT}\n"
        "import os\n"
        "import sys\n"
        "\n"
        f"SCRIPT = {script!r}\n"
        "\n"
        'if __name__ == "__main__":\n'
        "    os.execv(sys.executable, [sys.executable, SCRIPT, *sys.argv[1:]])\n"
    )


def cmd_text(script):
    return (
        "@echo off\n"
        f"REM {MARKER} for {ROOT}\n"
        f'python "{script}" %*\n'
    )


def is_our_wrapper(path):
    try:
        with open(path, encoding="utf-8") as handle:
            text = handle.read()
    except OSError:
        return False
    return MARKER in text


def dest_paths(prefix):
    unix = os.path.join(prefix, NAME)
    if os.name == "nt":
        return [unix + ".cmd", unix]
    return [unix]


def install(prefix, force=False):
    if not os.path.isfile(SCRIPT):
        raise SystemExit(f"missing {SCRIPT}")
    os.makedirs(prefix, exist_ok=True)
    written = []
    for dest in dest_paths(prefix):
        if os.path.isdir(dest):
            raise SystemExit(f"{dest} is a directory")
        if os.path.exists(dest) and not is_our_wrapper(dest) and not force:
            raise SystemExit(f"{dest} already exists; pass --force to replace it")
        text = cmd_text(SCRIPT) if dest.endswith(".cmd") else wrapper_text(SCRIPT)
        with open(dest, "w", encoding="utf-8", newline="\n") as handle:
            handle.write(text)
        mode = os.stat(dest).st_mode
        os.chmod(dest, mode | stat.S_IXUSR | stat.S_IXGRP | stat.S_IXOTH)
        written.append(dest)
    return written


def path_has(prefix):
    wanted = os.path.normcase(os.path.abspath(prefix))
    for entry in os.environ.get("PATH", "").split(os.pathsep):
        if not entry:
            continue
        if os.path.normcase(os.path.abspath(entry)) == wanted:
            return True
    return False


def main(argv=None):
    parser = argparse.ArgumentParser(
        prog="install_agent.py",
        description="Install nsmbu-agent onto the user PATH.",
    )
    parser.add_argument(
        "--prefix",
        default=default_prefix(),
        help="directory that receives nsmbu-agent (default: ~/.local/bin)",
    )
    parser.add_argument(
        "--force",
        action="store_true",
        help="replace a file that is not this wrapper",
    )
    args = parser.parse_args(argv)
    prefix = os.path.abspath(args.prefix)
    written = install(prefix, force=args.force)
    for dest in written:
        print(f"installed {dest}")
    if not path_has(prefix):
        print(f"{prefix} is not on PATH", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
