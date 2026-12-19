"""Every USA 1.3.0 course pack has an English name in course_names.cpp.

    python3 tools/scripting/checks/course_names.py
"""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
TABLE = ROOT / "runtime" / "src" / "mods" / "course_names.cpp"
PACKS = ROOT / "game" / "usa-1.3.0" / "content" / "Common" / "course_res_pack"


def fail(message):
    raise SystemExit(message)


def main():
    if not PACKS.is_dir():
        fail(f"USA 1.3.0 course packs are missing: {PACKS}")
    text = TABLE.read_text()
    names = dict(re.findall(r'\{\s*"(\d+-\d+)"\s*,\s*"([^"]*)"\s*\}', text))
    packs = sorted(path.stem for path in PACKS.glob("*.szs"))
    missing = [pack for pack in packs if not names.get(pack)]
    extra = sorted(set(names) - set(packs))
    empty = [pack for pack, name in names.items() if not name.strip()]
    if missing:
        fail(f"packs with no English name: {missing}")
    if empty:
        fail(f"empty English names: {empty}")
    if extra:
        fail(f"names with no dump pack: {extra}")
    if names.get("2-3") != "Fire Snake Cavern":
        fail(f"2-3 name is {names.get('2-3')!r}")
    if names.get("1-25") != "Acorn Plains Toad House":
        fail(f"1-25 name is {names.get('1-25')!r}")
    if names.get("12-1") != "The Boo Ballet":
        fail(f"12-1 name is {names.get('12-1')!r}")
    print(f"ok packs={len(packs)} names={len(names)}", flush=True)


if __name__ == "__main__":
    main()
