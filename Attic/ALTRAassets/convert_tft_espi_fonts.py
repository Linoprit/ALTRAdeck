import argparse
import re
from pathlib import Path


DEFAULT_FONTS = (
    "Font16",
    "Font32rle",
    "Font64rle",
    "Font72rle",
    "Font72x53rle",
    "Font7srle",
)


def _without_comments(text):
    return re.sub(r"/\*.*?\*/|//[^\n]*", "", text, flags=re.S)


def _active_source(text):
    macros = set()
    output = []
    stack = []
    active = True

    for line in text.splitlines():
        directive = re.match(r"\s*#\s*(\w+)\b(?:\s+(\w+))?", line)
        if not directive:
            if active:
                output.append(line)
            continue

        command, name = directive.groups()
        if command in ("ifdef", "ifndef"):
            if name is None:
                raise ValueError(f"missing macro name in {line.strip()}")
            parent_active = active
            condition = name in macros
            if command == "ifndef":
                condition = not condition
            stack.append((parent_active, condition, False))
            active = parent_active and condition
        elif command == "else":
            if not stack or stack[-1][2]:
                raise ValueError(f"unexpected #else in {line.strip()}")
            parent_active, condition, _ = stack[-1]
            stack[-1] = (parent_active, condition, True)
            active = parent_active and not condition
        elif command == "endif":
            if not stack:
                raise ValueError(f"unexpected #endif in {line.strip()}")
            active = stack.pop()[0]
        elif command == "define" and active and name:
            macros.add(name)
        elif command == "undef" and active and name:
            macros.discard(name)
        elif command in ("if", "elif"):
            raise ValueError(f"unsupported preprocessor condition: {line.strip()}")

    if stack:
        raise ValueError("unclosed preprocessor conditional")
    return "\n".join(output)


def _array_body(text, name, pointer=False):
    pointer_part = r"\s*\*\s*const" if pointer else ""
    pattern = re.compile(
        rf"PROGMEM\s+const\s+unsigned\s+char{pointer_part}\s+"
        rf"{re.escape(name)}\s*\[\s*\d*\s*\]\s*=\s*\{{(.*?)\}}\s*;",
        re.S,
    )
    match = pattern.search(text)
    if not match:
        raise ValueError(f"array {name} was not found")
    return match.group(1)


def _numbers(body):
    return [int(value, 0) for value in re.findall(r"0[xX][0-9A-Fa-f]+|\d+", body)]


def _pack_pixels(pixels):
    packed = bytearray((len(pixels) + 7) // 8)
    for index, pixel in enumerate(pixels):
        if pixel:
            packed[index // 8] |= 0x80 >> (index & 7)
    return packed


def _decode_rle(data, pixel_count, source_name, character):
    pixels = []
    for run in data:
        count = (run & 0x7F) + 1
        count = min(count, pixel_count - len(pixels))
        pixels.extend([bool(run & 0x80)] * count)
        if len(pixels) == pixel_count:
            break
    if len(pixels) != pixel_count:
        raise ValueError(
            f"{source_name}: RLE data is incomplete for character {character:#04x}"
        )
    return pixels


def _python_bytes(data):
    chunks = [
        "    b'" + "".join(f"\\x{byte:02x}" for byte in data[start:start + 48]) + "'"
        for start in range(0, len(data), 48)
    ]
    return "(\n" + "\n".join(chunks) + "\n)"


def convert_font(source_dir, output_dir, font_name):
    header = source_dir / f"{font_name}.h"
    source = source_dir / f"{font_name}.c"
    if not header.is_file() or not source.is_file():
        raise ValueError(f"{font_name}: expected matching .h and .c source files")

    header_text = _without_comments(header.read_text(encoding="utf-8"))
    source_text = _active_source(
        _without_comments(source.read_text(encoding="utf-8"))
    )
    table_match = re.search(r"\bwidtbl_(f\w+)\s*\[\s*(\d+)\s*\]", source_text)
    if not table_match:
        raise ValueError(f"{font_name}: width table was not found")
    tag, count_text = table_match.groups()
    count = int(count_text)

    def header_value(key):
        match = re.search(rf"^\s*#define\s+{re.escape(key)}\s+(\d+)\s*$",
            header_text, re.M)
        if not match:
            raise ValueError(f"{font_name}: {key} was not found")
        return int(match.group(1))

    height = header_value(f"chr_hgt_{tag}")
    baseline = header_value(f"baseline_{tag}")
    first = header_value(f"firstchr_{tag}")
    if header_value(f"nr_chrs_{tag}") != count:
        raise ValueError(f"{font_name}: glyph count does not match its header")

    widths = _numbers(_array_body(source_text, f"widtbl_{tag}"))
    pointers = re.findall(
        r"\bchr_\w+\b", _array_body(source_text, f"chrtbl_{tag}", pointer=True)
    )
    if len(widths) != count or len(pointers) != count:
        raise ValueError(f"{font_name}: invalid width or character table")

    char_arrays = {}
    array_pattern = re.compile(
        r"PROGMEM\s+const\s+unsigned\s+char\s+(chr_\w+)\s*"
        r"\[\s*\d*\s*\]\s*=\s*\{(.*?)\}\s*;",
        re.S,
    )
    for match in array_pattern.finditer(source_text):
        char_arrays[match.group(1)] = _numbers(match.group(2))

    is_rle = font_name.endswith("rle")
    bitmap = bytearray()
    glyphs = bytearray()
    for index, (width, pointer) in enumerate(zip(widths, pointers)):
        character = first + index
        if width > 0xFF or height > 0xFF:
            raise ValueError(f"{font_name}: glyph dimensions exceed the runtime format")
        if pointer not in char_arrays:
            raise ValueError(f"{font_name}: missing character data {pointer}")
        data = char_arrays[pointer]
        pixel_count = width * height
        if is_rle:
            pixels = _decode_rle(data, pixel_count, font_name, character)
        else:
            if height == 0 or len(data) % height:
                raise ValueError(f"{font_name}: invalid bitmap data for {character:#04x}")
            row_bytes = len(data) // height
            pixels = [
                column < row_bytes * 8
                and bool(data[row * row_bytes + column // 8] & (0x80 >> (column & 7)))
                for row in range(height)
                for column in range(width)
            ]

        offset = len(bitmap)
        if offset > 0xFFFF:
            raise ValueError(f"{font_name}: bitmap exceeds the runtime offset limit")
        bitmap.extend(_pack_pixels(pixels))
        glyphs.extend((
            offset & 0xFF,
            (offset >> 8) & 0xFF,
            width,
            height,
            width,
            0,
            (-baseline) & 0xFF,
        ))

    output_dir.mkdir(parents=True, exist_ok=True)
    target = output_dir / f"{font_name}.py"
    output = (
        f"# Converted from TFT_eSPI/Fonts/{font_name}.h and {font_name}.c.\n"
        f"# Original fixed-height font data; baseline is preserved for GFX rendering.\n"
        f"FIRST = {first}\n"
        f"LAST = {first + count - 1}\n"
        f"Y_ADVANCE = {height}\n"
        f"BITMAP = {_python_bytes(bitmap)}\n"
        f"GLYPHS = {_python_bytes(glyphs)}\n"
        "FONT_DATA = (FIRST, LAST, Y_ADVANCE, BITMAP, GLYPHS)\n"
    )
    target.write_text(output, encoding="ascii")
    return target


def main():
    parser = argparse.ArgumentParser(
        description="Convert fixed-height TFT_eSPI bitmap and RLE fonts."
    )
    parser.add_argument("source_dir", type=Path)
    parser.add_argument("output_dir", type=Path)
    parser.add_argument("fonts", nargs="*", default=DEFAULT_FONTS)
    args = parser.parse_args()

    failures = []
    for font_name in args.fonts:
        try:
            print(convert_font(args.source_dir, args.output_dir, font_name))
        except (OSError, ValueError) as error:
            failures.append(str(error))
    if failures:
        raise SystemExit("\n".join(failures))


if __name__ == "__main__":
    main()
