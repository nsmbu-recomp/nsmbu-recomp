"""Run tools/scripting files and inline Python with nsmbu imported."""
import io
import os
import sys
from contextlib import redirect_stderr, redirect_stdout

from .errors import CliError, EXIT_USAGE
from .live import bind_session
from .paths import CLI_DIR, LIB_DIR, SCRIPTING_DIR

SKIP_DIRS = {"replays", "tests", "__pycache__"}


def _skip_name(name):
    return (
        not name.endswith(".py")
        or name.startswith("test_")
        or name.startswith("_")
        or name in ("__init__.py", "__main__.py")
    )


def list_scripts():
    names = []
    for dirpath, dirnames, filenames in os.walk(SCRIPTING_DIR):
        dirnames[:] = [
            name
            for name in dirnames
            if name not in SKIP_DIRS and not name.startswith(".")
        ]
        for name in filenames:
            if _skip_name(name):
                continue
            rel = os.path.relpath(os.path.join(dirpath, name), SCRIPTING_DIR)
            names.append(rel.replace(os.sep, "/"))
    return sorted(names)


def _under_scripting(path):
    scripting = os.path.abspath(SCRIPTING_DIR)
    path = os.path.abspath(path)
    return path == scripting or path.startswith(scripting + os.sep)


def resolve_script(name):
    raw = name
    scripting = os.path.abspath(SCRIPTING_DIR)
    if os.path.isabs(raw):
        path = os.path.abspath(raw)
    else:
        path = os.path.abspath(os.path.join(SCRIPTING_DIR, raw))
        if not os.path.isfile(path):
            matches = [
                os.path.join(SCRIPTING_DIR, rel)
                for rel in list_scripts()
                if os.path.basename(rel) == os.path.basename(raw)
            ]
            if len(matches) == 1:
                path = os.path.abspath(matches[0])
    if not _under_scripting(path):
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
    if _skip_name(os.path.basename(path)):
        raise CliError(
            "script run does not launch test_ or helper files",
            code="USAGE",
            exit_code=EXIT_USAGE,
            suggested_action="Run the unit test with python3 instead.",
        )
    return path


def cmd_script_list(_opts):
    names = list_scripts()
    return names, "\n".join(names)


def _prepare_paths(path):
    for folder in (CLI_DIR, SCRIPTING_DIR, LIB_DIR, os.path.dirname(path)):
        if folder and folder not in sys.path:
            sys.path.insert(0, folder)


def _exec_source(nsmbu, source, filename, argv):
    stdout = io.StringIO()
    stderr = io.StringIO()
    namespace = {"nsmbu": nsmbu, "__name__": "__main__", "__file__": filename}
    old_argv = sys.argv
    sys.argv = list(argv)
    try:
        with redirect_stdout(stdout), redirect_stderr(stderr):
            exec(compile(source, filename, "exec"), namespace, namespace)
    except SystemExit as exc:
        code = exc.code
        if code in (None, 0):
            return stdout.getvalue(), stderr.getvalue(), 0
        if isinstance(code, int):
            raise CliError(
                stderr.getvalue().strip() or stdout.getvalue().strip() or f"script exited {code}",
                code="SCRIPT",
                exit_code=code if code in (1, 2, 4, 5) else 1,
                details={"stdout": stdout.getvalue(), "stderr": stderr.getvalue()},
                suggested_action="Read the script output and fix the check.",
            ) from exc
        raise CliError(
            str(code),
            code="SCRIPT",
            exit_code=1,
            details={"stdout": stdout.getvalue(), "stderr": stderr.getvalue()},
            suggested_action="Read the script output and fix the check.",
        ) from exc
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
            details={"stderr": stderr.getvalue(), "stdout": stdout.getvalue()},
        ) from exc
    finally:
        sys.argv = old_argv
    return stdout.getvalue(), stderr.getvalue(), 0


def require_session(opts, command):
    if opts.session_given:
        return
    raise CliError(
        f"{command} needs -s NAME",
        code="USAGE",
        exit_code=EXIT_USAGE,
        suggested_action=f"Pass nsmbu-agent {command} -s NAME.",
    )


def cmd_script_run(opts):
    require_session(opts, "script run")
    path = resolve_script(opts.file)
    extra = list(opts.args or [])
    if extra and extra[0] == "--":
        extra = extra[1:]
    nsmbu = bind_session(opts)
    _prepare_paths(path)
    with open(path, encoding="utf-8") as fh:
        source = fh.read()
    stdout, stderr, _code = _exec_source(nsmbu, source, path, [path, *extra])
    if stderr:
        sys.stderr.write(stderr)
    rel = os.path.relpath(path, SCRIPTING_DIR).replace(os.sep, "/")
    data = {
        "file": rel,
        "session": opts.session,
        "exit": 0,
        "stdout": stdout,
        "stderr": stderr,
    }
    human = stdout.rstrip() or f"ran {rel}"
    return data, human


def _read_py_source(opts):
    extra = list(getattr(opts, "args", None) or [])
    if opts.code is not None:
        return opts.code, "<py>", extra
    if opts.file == "-" or (opts.file is None and not sys.stdin.isatty()):
        return sys.stdin.read(), "<stdin>", extra
    if not opts.file:
        raise CliError(
            "py needs -c CODE, a file, or stdin",
            code="USAGE",
            exit_code=EXIT_USAGE,
            suggested_action="Pass py -c 'print(nsmbu.status())'.",
        )
    path = opts.file
    if not os.path.isabs(path):
        try:
            path = resolve_script(path)
        except CliError:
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
        return fh.read(), path, extra


def cmd_py(opts):
    require_session(opts, "py")
    nsmbu = bind_session(opts)
    source, filename, extra = _read_py_source(opts)
    if filename not in ("<py>", "<stdin>"):
        _prepare_paths(filename)
        argv = [filename, *extra]
    else:
        _prepare_paths(SCRIPTING_DIR)
        argv = [filename, *extra]
    out, err, _code = _exec_source(nsmbu, source, filename, argv)
    if err:
        sys.stderr.write(err)
    data = {"stdout": out, "stderr": err, "session": opts.session}
    human = out.rstrip()
    return data, human
