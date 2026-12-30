#!/usr/bin/env python3
"""Embed stored button-glyph PNGs as RGBA tables."""

from __future__ import annotations

import sys
from pathlib import Path

from PIL import Image


def main() -> int:
    if len(sys.argv) != 3:
        print("usage: embed_button_glyphs.py GLYPH_DIR OUT.inc", file=sys.stderr)
        return 2
    root = Path(sys.argv[1])
    dst = Path(sys.argv[2])
    entries: list[tuple[str, str, int, int, bytes]] = []
    for style in ("xbox", "playstation", "keyboard"):
        folder = root / style
        if not folder.is_dir():
            print(f"missing glyph folder {folder}", file=sys.stderr)
            return 1
        for path in sorted(folder.glob("*.png")):
            image = Image.open(path).convert("RGBA")
            entries.append((style, path.stem, image.size[0], image.size[1], image.tobytes()))
    if not entries:
        print(f"no glyphs in {root}", file=sys.stderr)
        return 1

    lines = [
        "/* Generated from runtime/glyphs. Do not edit. */",
        "struct StoredGlyphArt {",
        "    const char* style;",
        "    const char* name;",
        "    int width;",
        "    int height;",
        "    const unsigned char* rgba;",
        "};",
        "",
    ]
    for i, (style, name, width, height, data) in enumerate(entries):
        lines.append(f"static const unsigned char kGlyphArt{i}[] = {{")
        for off in range(0, len(data), 16):
            chunk = ", ".join("%3d" % b for b in data[off : off + 16])
            lines.append(f"    {chunk},")
        lines.append("};")
        lines.append("")
    lines.append("static const StoredGlyphArt kStoredGlyphs[] = {")
    for i, (style, name, width, height, _data) in enumerate(entries):
        lines.append(f'    {{"{style}", "{name}", {width}, {height}, kGlyphArt{i}}},')
    lines.append("};")
    lines.append(f"static const int kStoredGlyphCount = {len(entries)};")
    lines.append("")
    dst.parent.mkdir(parents=True, exist_ok=True)
    dst.write_text("\n".join(lines))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
