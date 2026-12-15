#!/usr/bin/env python3
"""Unit tests for decomp upstream sync helpers."""

import unittest
from pathlib import Path

import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from sync_upstream import PRESETS, flatten_sources, load_sources  # noqa: E402


class SourcesCatalogTests(unittest.TestCase):
    def test_catalog_has_core_libs(self) -> None:
        catalog = flatten_sources(load_sources())
        for key in ("game", "headers", "lib.sead", "lib.Eft", "lib.ffl"):
            self.assertIn(key, catalog, msg=f"missing {key}")

    def test_port_preset_keys_exist(self) -> None:
        catalog = flatten_sources(load_sources())
        for key in PRESETS["port"]:
            self.assertIn(key, catalog, msg=f"port preset missing {key}")

    def test_headers_defines_fork(self) -> None:
        catalog = flatten_sources(load_sources())
        self.assertIn("fork", catalog["headers"])

    def test_sources_file_exists(self) -> None:
        path = Path(__file__).resolve().parent / "sources.toml"
        self.assertTrue(path.is_file())


if __name__ == "__main__":
    unittest.main()