# py

`py` runs a snippet or a Python file with `nsmbu` bound.
`py` requires `-s NAME`.
The runner imports `nsmbu` and binds that session.
It does not inject a bare `open` name.
File reads still use the builtin `open`.

```bash
nsmbu-agent script list
nsmbu-agent py -s play checks/noclip_alive.py
nsmbu-agent py -s play /path/to/scratch.py
nsmbu-agent py -s play -c 'print(nsmbu.status())'
nsmbu-agent py -s play -
```

`-c CODE` runs a snippet.
`-` reads the snippet from stdin.
A catalog file path is relative to `tools/scripting/`.
A basename that matches one listed file is enough.
`script list` names those catalog files.
A scratch file uses an absolute path, or a path that exists from the current directory.

## Catalog

`tools/scripting/` holds golden repros and e2e checks.
Reuse a catalog file that already covers the check.
Add a new file there only for a lasting repro or e2e check.
Keep that folder as clean examples.
Put a one-off, debug, or variation script in a scratch file outside that folder.
Name a catalog file for the check.
Leave a catalog file in that folder when the run finishes.
Search `docs/game/script/script-checks.md` before you add a catalog file.

`script run FILE` runs a catalog file on this session.
Prefer `py` when the file calls the bound `nsmbu` API.
`script list` omits `replays`, `tests`, names that start with `test_` or `_`, and `__init__.py`.

A snippet or file calls the module-level API:

```python
nsmbu.open("1-1").press("A")
print(nsmbu.status())
print(nsmbu.name())
```

`nsmbu.name()` is the bound session name.
Extra words after the file go to `sys.argv`.

The Python call list, fly path, teleport, and overlay helpers are in `python.md`.
Named waits from the shell are in `waits.md`.
