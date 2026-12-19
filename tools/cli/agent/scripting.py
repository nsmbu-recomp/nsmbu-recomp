"""Run tools/scripting files and inline Python with nsmbu imported."""
import io
import os
import subprocess
import sys
from contextlib import redirect_stderr, redirect_stdout

from .errors import CliError, EXIT_USAGE
from .live import bind_session
from .paths import ROOT, SCRIPTING_DIR


def list_scripts():
    names = []
    for name in sorted(os.listdir(SCRIPTING_DIR)):
        if not name.endswith(".py"):
            continue
        if name.startswith("test_") or name == "__init__.py":
            continue
        names.append(name)
    return names


def resolve_script(name):
    raw = name
    if os.path.isabs(raw):
        path = os.path.abspath(raw)
    else:
        base = os.path.basename(raw)
        path = os.path.abspath(os.path.join(SCRIPTING_DIR, base if raw == base else raw))
        if raw != base and not path.startswith(SCRIPTING_DIR + os.sep):
            path = os.path.abspath(os.path.join(SCRIPTING_DIR, raw))
    scripting = os.path.abspath(SCRIPTING_DIR)
    if path != scripting and not path.startswith(scripting + os.sep):
        raise CliError(
            f"script must live in tools/scripting: {name}",
            code="USAGE",
            exit_code=EXIT_USAGE,
            suggested_action="Pass a file name from script list.",
        )
    if not os.path.isfile(path):
        raise CliError(
            f"script not found: {name}",
            code="USAGE",
            exit_code=EXIT_USAGE,
            suggested_action="Run script list and pass one of those files.",
        )
    if os.path.basename(path).startswith("test_"):
        raise CliError(
            "script run does not launch test_ files",
            code="USAGE",
            exit_code=EXIT_USAGE,
            suggested_action="Run the unit test with python3 instead.",
        )
    return path


def cmd_script_list(_opts):
    names = list_scripts()
    return names, "\n".join(names)


def cmd_script_run(opts):
    path = resolve_script(opts.file)
    extra = list(opts.args or [])
    if extra and extra[0] == "--":
        extra = extra[1:]
    cmd = [sys.executable, path, "-s", opts.session, *extra]
    proc = subprocess.run(
        cmd,
        cwd=ROOT,
        capture_output=True,
        text=True,
    )
    data = {
        "file": os.path.basename(path),
        "session": opts.session,
        "exit": proc.returncode,
        "stdout": proc.stdout,
        "stderr": proc.stderr,
    }
    if proc.returncode != 0:
        raise CliError(
            proc.stderr.strip() or proc.stdout.strip() or f"script exited {proc.returncode}",
            code="SCRIPT",
            exit_code=proc.returncode if proc.returncode in (1, 2, 4, 5) else 1,
            details=data,
            suggested_action="Read the script output and fix the check.",
        )
    human = proc.stdout.rstrip() or f"ran {os.path.basename(path)}"
    return data, human


def _read_py_source(opts):
    if opts.code is not None:
        return opts.code, "<py>"
    if opts.file == "-" or (opts.file is None and not sys.stdin.isatty()):
        return sys.stdin.read(), "<stdin>"
    if not opts.file:
        raise CliError(
            "py needs -c CODE, a file, or stdin",
            code="USAGE",
            exit_code=EXIT_USAGE,
            suggested_action="Pass py -c 'print(nsmbu.status())'.",
        )
    path = opts.file
    if not os.path.isabs(path):
        candidate = os.path.join(SCRIPTING_DIR, path)
        path = candidate if os.path.isfile(candidate) else os.path.abspath(path)
    if not os.path.isfile(path):
        raise CliError(
            f"python file not found: {opts.file}",
            code="USAGE",
            exit_code=EXIT_USAGE,
            suggested_action="Pass an existing .py path.",
        )
    with open(path, encoding="utf-8") as fh:
        return fh.read(), path


def cmd_py(opts):
    nsmbu = bind_session(opts)
    source, filename = _read_py_source(opts)
    stdout = io.StringIO()
    stderr = io.StringIO()
    namespace = {"nsmbu": nsmbu, "__name__": "__main__"}
    try:
        with redirect_stdout(stdout), redirect_stderr(stderr):
            exec(compile(source, filename, "exec"), namespace, namespace)
    except nsmbu.GameError as exc:
        from .errors import from_game_error

        raise from_game_error(exc) from exc
    except CliError:
        raise
    except Exception as exc:
        raise CliError(
            f"{type(exc).__name__}: {exc}",
            code="PY",
            suggested_action="Fix the snippet and run py again.",
            details={"stderr": stderr.getvalue()},
        ) from exc
    out = stdout.getvalue()
    err = stderr.getvalue()
    if err:
        sys.stderr.write(err)
    data = {"stdout": out, "stderr": err, "session": opts.session}
    human = out.rstrip()
    return data, human
