"""Actor profile id -> symbol and English name (from vendored ProfileInfo.cpp)."""
from __future__ import annotations

import json
import os
from functools import lru_cache

from .paths import PACKAGE_DIR

_JSON = os.path.join(PACKAGE_DIR, "actor_profiles.json")


@lru_cache(maxsize=1)
def _catalog() -> dict:
    with open(_JSON, encoding="utf-8") as f:
        return json.load(f)


@lru_cache(maxsize=1)
def _by_id() -> dict[int, dict]:
    out: dict[int, dict] = {}
    for row in _catalog().get("profiles") or []:
        out[int(row["id"])] = row
    return out


def profile_row(profile_id: int) -> dict | None:
    """Return one catalog row or None if the id is unknown."""
    return _by_id().get(int(profile_id))


def profile_symbol(profile_id: int) -> str | None:
    row = profile_row(profile_id)
    return row["symbol"] if row else None


def profile_name(profile_id: int) -> str | None:
    """English gameplay name when documented; else the decomp symbol; else None."""
    row = profile_row(profile_id)
    if not row:
        return None
    if row.get("english"):
        return row["english"]
    sym = row.get("symbol")
    if sym and not sym.isdigit() and len(sym) != 3:
        return sym
    return None