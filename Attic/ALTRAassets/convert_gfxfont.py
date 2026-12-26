import argparse
import re
from pathlib import Path


def _without_comments(text):
    return re.sub(r"/\*.*?\*/|//[^\n]*", "", text, flags=re.S)


def _without_extended_tomthumb(text):
    pattern = re.compile(
        r"(?ms)^[ \t]*#if\s*\(TOMTHUMB_USE_EXTENDED\)\s*(.*?)"
        r"^[ \t]*#endif[^\n]*(?:\n|$)"
    )

    def select_default(match):
        branches = match.group(1).split("#else", 1)
        return branches[1] if len(branches) == 2 else ""

    return pattern.sub(select_default, text)


def _parse_integer(value, text):
    value = value.strip()
    if value.startswith("0x") or value.startswith("0X"):
        return int(value, 16)
    if value.isdigit():
        return int(value)
    definition = re.search(
        rf"^\s*#define\s+{re.escape(value)}\s+(0[xX][0-9A-Fa-f]+|\d+)",
        text,
        re.M,
    )
    if not definition:
        raise ValueError(f"cannot resolve integer value {value!r}")
    return int(definition.group(1), 0)


def parse_c_header(path):
    text = path.read_text(encoding="utf-8")
    if path.name == "TomThumb.h":
        text = _without_extended_tomthumb(text)
    text = _without_comments(text)

    bitmap_match = re.search(
        r"const\s+uint8_t\s+(\w+)\s*\[\]\s*(?:PROGMEM\s*)?=\s*\{(.*?)\}\s*;",
        text,
        re.S,
    )
    glyph_match = re.search(
        r"const\s+GFXglyph\s+(\w+)\s*\[\]\s*(?:PROGMEM\s*)?=\s*\{(.*?)\}\s*;",
        text,
        re.S,
    )
    font_match = re.search(
        r"const\s+GFXfont\s+(\w+)\s*(?:PROGMEM\s*)?=\s*\{[^,]+,\s*"
        r"[^,]+,\s*(0[xX][0-9A-Fa-f]+|\d+)\s*,\s*"
        r"(0[xX][0-9A-Fa-f]+|\d+|[A-Za-z_]\w*)\s*,\s*(\d+)\s*\}",
        text,
        re.S,
    )
    if not bitmap_match or not glyph_match or not font_match:
        raise ValueError("input is not a recognized Adafruit GFXfont header")

    def parse_numbers(section):
        return [
            int(value, 0)
            for value in re.findall(
                r"(?<![\w.])-?(?:0[xX][0-9A-Fa-f]+|\d+)", section
            )
        ]

    bitmap = parse_numbers(bitmap_match.group(2))
    glyphs = []
    for entry in re.findall(r"\{([^}]+)\}", glyph_match.group(2)):
        values = parse_numbers(entry)
        if len(values) != 6:
            raise ValueError(f"invalid GFXglyph entry in {path.name}: {entry}")
        glyphs.append(tuple(values))

    name = font_match.group(1)
    first = _parse_integer(font_match.group(2), text)
    last = _parse_integer(font_match.group(3), text)
    y_advance = int(font_match.group(4))
    if len(glyphs) != last - first + 1:
        raise ValueError(
            f"{path.name}: got {len(glyphs)} glyphs for character range "
            f"{first:#x}..{last:#x}"
        )
    for offset, width, height, advance, x_offset, y_offset in glyphs:
        if min(offset, width, height, advance) < 0:
            raise ValueError(f"negative unsigned glyph field in {path.name}")
        if offset + (width * height + 7) // 8 > len(bitmap):
            raise ValueError(f"glyph bitmap extends past bitmap data in {path.name}")
        if not -128 <= x_offset <= 127 or not -128 <= y_offset <= 127:
            raise ValueError(f"glyph offset out of range in {path.name}")
    if len(bitmap) > 0xFFFF:
        raise ValueError(f"font bitmap is too large for the built-in format: {path.name}")
    return name, first, last, y_advance, bitmap, glyphs


def _font_binary(glyphs):
    data = bytearray()
    for offset, width, height, advance, x_offset, y_offset in glyphs:
        if offset > 0xFFFF or max(width, height, advance) > 0xFF:
            raise ValueError("font glyph field exceeds the supported range")
        data.extend(
            (
                offset & 0xFF,
                (offset >> 8) & 0xFF,
                width,
                height,
                advance,
                x_offset & 0xFF,
                y_offset & 0xFF,
            )
        )
    return bytes(data)


def _python_bytes(data):
    return "b'" + "".join(f"\\x{byte:02x}" for byte in data) + "'"


def convert_python(source, output_dir):
    name, first, last, y_advance, bitmap, glyphs = parse_c_header(source)
    output_dir.mkdir(parents=True, exist_ok=True)
    target = output_dir / f"{name}.py"
    attribution = (
        "# TomThumb attribution and license: see LICENSE.TomThumb.txt.\n"
        if name == "TomThumb"
        else ""
    )
    output = f'''# Converted from the Adafruit GFX font {name}.
# License and attribution: see LICENSE.Adafruit-GFX.txt.
{attribution}FIRST = {first}
LAST = {last}
Y_ADVANCE = {y_advance}
BITMAP = {_python_bytes(bytes(bitmap))}
GLYPHS = {_python_bytes(_font_binary(glyphs))}
FONT_DATA = (FIRST, LAST, Y_ADVANCE, BITMAP, GLYPHS)
'''
    target.write_text(output, encoding="ascii")
    return target


def convert_c_header(source, output_dir):
    name, first, last, y_advance, bitmap, glyphs = parse_c_header(source)
    output_dir.mkdir(parents=True, exist_ok=True)
    target = output_dir / f"{name}.afont.h"
    bitmap_lines = []
    for start in range(0, len(bitmap), 12):
        bitmap_lines.append(
            "    " + ", ".join(f"0x{value:02X}" for value in bitmap[start:start + 12]) + ","
        )
    glyph_lines = [
        f"    {{{offset}u, {width}u, {height}u, {advance}u, {x_offset}, {y_offset}}},"
        for offset, width, height, advance, x_offset, y_offset in glyphs
    ]
    output = f"""#ifndef ALTRA_GFXFONT_{name.upper()}_H
#define ALTRA_GFXFONT_{name.upper()}_H

#include "fxbuf.h"

static const uint8_t {name}_Bitmap[] = {{
{chr(10).join(bitmap_lines)}
}};

static const altra_gfxglyph_t {name}_Glyph[] = {{
{chr(10).join(glyph_lines)}
}};

static const altra_gfxfont_t {name} = {{
    {name}_Bitmap,
    {name}_Glyph,
    {first}u,
    {last}u,
    {y_advance}u,
}};

#endif
"""
    target.write_text(output, encoding="ascii")
    return target


def main():
    parser = argparse.ArgumentParser(
        description="Convert Adafruit GFX font headers to runtime Python or C."
    )
    parser.add_argument("source", type=Path, help="font header or directory of headers")
    parser.add_argument(
        "--all",
        action="store_true",
        help="convert every .h file in the source directory",
    )
    parser.add_argument("--output-dir", type=Path)
    parser.add_argument(
        "--format", choices=("python", "c"), default="python",
        help="output format (default: python)",
    )
    args = parser.parse_args()

    sources = sorted(args.source.glob("*.h")) if args.all else [args.source]
    if args.all and not args.source.is_dir():
        parser.error("--all requires source to be a directory")
    output_dir = args.output_dir or (args.source if args.source.is_dir() else args.source.parent)

    convert = convert_python if args.format == "python" else convert_c_header
    failures = []
    for source in sources:
        try:
            print(convert(source, output_dir))
        except (OSError, ValueError) as error:
            failures.append(f"{source.name}: {error}")
    if failures:
        raise SystemExit("\n".join(failures))


if __name__ == "__main__":
    main()
