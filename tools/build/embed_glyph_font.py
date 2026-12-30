#!/usr/bin/env python3
"""Write a C include that embeds the button-glyph TrueType font."""

import sys
from pathlib import Path


def main() -> int:
    if len(sys.argv) != 3:
        print("usage: embed_glyph_font.py FONT.ttf OUT.inc", file=sys.stderr)
        return 2
    src = Path(sys.argv[1])
    dst = Path(sys.argv[2])
    data = src.read_bytes()
    dst.parent.mkdir(parents=True, exist_ok=True)
    lines = [
        "/* Generated from %s. Do not edit. */" % src.name,
        "static const unsigned char kGlyphFont[] = {",
    ]
    for i in range(0, len(data), 16):
        chunk = ", ".join("%3d" % b for b in data[i : i + 16])
        lines.append("    %s," % chunk)
    lines.append("};")
    lines.append("static const int kGlyphFontSize = %d;" % len(data))
    lines.append("")
    dst.write_text("\n".join(lines))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
