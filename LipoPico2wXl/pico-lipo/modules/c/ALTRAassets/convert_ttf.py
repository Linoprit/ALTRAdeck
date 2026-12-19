#!/usr/bin/env python3
"""Convert a TTF/OTF font to the ALTRAassets/fonts Python format."""

import argparse
from pathlib import Path
import struct

from PIL import ImageFont


def pack_glyph_bits(mask, width, height, threshold):
    """Pack a 1-bit glyph bitmap (MSB first, row-major) into bytes."""
    if width == 0 or height == 0:
        return b""

    out = bytearray()
    current_byte = 0
    bit_count = 0

    for y in range(height):
        for x in range(width):
            pixel = mask.getpixel((x, y))
            current_byte = (current_byte << 1) | (1 if pixel >= threshold else 0)
            bit_count += 1
            if bit_count == 8:
                out.append(current_byte)
                current_byte = 0
                bit_count = 0

    if bit_count > 0:
        out.append(current_byte << (8 - bit_count))

    return bytes(out)


def convert_ttf(ttf_path, size, first=32, last=126, threshold=128):
    """Convert a TTF font at the given pixel size to ALTRA font data."""
    font = ImageFont.truetype(str(ttf_path), size=size)
    ascent, descent = font.getmetrics()
    y_advance = max(1, ascent + descent)

    bitmap = bytearray()
    glyphs = bytearray()

    for code in range(first, last + 1):
        ch = chr(code)
        x_advance = max(0, min(255, int(round(font.getlength(ch)))))
        bbox = font.getbbox(ch, anchor="ls")

        if bbox is None:
            width = 0
            height = 0
            x_offset = 0
            y_offset = 0
            glyph_bytes = b""
        else:
            left, top, right, bottom = bbox
            width = max(0, right - left)
            height = max(0, bottom - top)
            x_offset = max(-128, min(127, left))
            y_offset = max(-128, min(127, top))
            if width > 0 and height > 0:
                mask = font.getmask(ch, mode="L")
                glyph_bytes = pack_glyph_bits(mask, width, height, threshold)
            else:
                glyph_bytes = b""

        bitmap_offset = len(bitmap)
        if bitmap_offset > 0xFFFF:
            raise ValueError(
                f"Bitmap size exceeds 65535 bytes at char {code!r}; "
                "try a smaller --size"
            )

        bitmap.extend(glyph_bytes)
        glyphs.extend(
            struct.pack(
                "<HBBBbb",
                bitmap_offset,
                min(255, width),
                min(255, height),
                x_advance,
                x_offset,
                y_offset,
            )
        )

    return {
        "first": first,
        "last": last,
        "y_advance": y_advance,
        "bitmap": bytes(bitmap),
        "glyphs": bytes(glyphs),
    }


def write_font_module(output_path, source_name, size, data):
    """Write converted font data as an ALTRAassets/fonts Python module."""
    lines = [
        f"# Converted from {source_name} at size {size}px.",
        f"FIRST = {data['first']}",
        f"LAST = {data['last']}",
        f"Y_ADVANCE = {data['y_advance']}",
        f"BITMAP = {repr(data['bitmap'])}",
        f"GLYPHS = {repr(data['glyphs'])}",
        "FONT_DATA = (FIRST, LAST, Y_ADVANCE, BITMAP, GLYPHS)",
        "",
    ]
    output_path.parent.mkdir(parents=True, exist_ok=True)
    output_path.write_text("\n".join(lines), encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(
        description="Convert a TTF font to ALTRAassets/fonts Python format."
    )
    parser.add_argument(
        "ttf",
        nargs="?",
        default="/home/harald/Downloads/VCR_OSD_MONO_1.001.ttf",
        help="Path to the input TTF/OTF file",
    )
    parser.add_argument(
        "-s",
        "--size",
        type=int,
        default=16,
        help="Font size in pixels (scales output smaller or larger)",
    )
    parser.add_argument(
        "-o",
        "--output",
        help="Output .py file path (defaults to ALTRAassets/fonts/<name>_<size>.py)",
    )
    parser.add_argument(
        "--first",
        type=int,
        default=32,
        help="First ASCII character code (default: 32)",
    )
    parser.add_argument(
        "--last",
        type=int,
        default=126,
        help="Last ASCII character code (default: 126)",
    )
    parser.add_argument(
        "--threshold",
        type=int,
        default=128,
        help="1-bit alpha threshold 1..255 (default: 128)",
    )
    args = parser.parse_args()

    ttf_path = Path(args.ttf)
    if args.output:
        output_path = Path(args.output)
    else:
        stem = "".join(
            ch if ("0" <= ch <= "9" or "A" <= ch <= "Z" or "a" <= ch <= "z" or ch == "_") else "_"
            for ch in ttf_path.stem
        )
        fonts_dir = Path(__file__).resolve().parent / "fonts"
        output_path = fonts_dir / f"{stem}_{args.size}.py"

    data = convert_ttf(
        ttf_path,
        size=args.size,
        first=args.first,
        last=args.last,
        threshold=args.threshold,
    )
    write_font_module(output_path, ttf_path.name, args.size, data)
    print(
        f"Wrote {output_path} (Y_ADVANCE={data['y_advance']}, "
        f"BITMAP={len(data['bitmap'])}B, GLYPHS={len(data['glyphs'])}B)"
    )


if __name__ == "__main__":
    main()
