#!/usr/bin/env python3
"""Index the FusionPixel12 BDF and embed the glyphs needed without an SD card."""

import argparse
from collections import Counter
import shutil
import struct
from pathlib import Path

from locale_resources import CHINESE, DEFAULT_LANGUAGE, discover_catalogs

INDEX_MAGIC = b"UFN2"
FONT_BASENAME = "FusionPixel12"
INDEX_ENTRY = struct.Struct("<IIBBBbb3x")
def read_bdf(path):
    """Return codepoint -> (bitmap offset, advance, width, height, x, y, bitmap)."""
    glyphs = {}
    with path.open("rb") as font:
        encoding = None
        advance = None
        box = None
        while line := font.readline():
            fields = line.split()
            if not fields:
                continue
            command = fields[0]
            if command == b"STARTCHAR":
                encoding = advance = box = None
            elif command == b"ENCODING":
                encoding = int(fields[1])
            elif command == b"DWIDTH":
                advance = int(fields[1])
            elif command == b"BBX":
                box = tuple(map(int, fields[1:]))
            elif command == b"BITMAP":
                if encoding is None or advance is None or box is None:
                    raise ValueError("Incomplete BDF glyph")
                width, height, x, y = box
                offset = font.tell()
                row_bytes = (width + 7) // 8
                if not (
                    0 <= width <= 24
                    and 0 <= height <= 16
                    and 0 <= advance <= 255
                    and -128 <= x <= 127
                    and -128 <= y <= 127
                ):
                    raise ValueError(f"Unsupported glyph metrics U+{encoding:04X}: {box}")
                rows = []
                for _ in range(height):
                    row = font.readline()
                    if not row.endswith(b"\n") or len(row) != row_bytes * 2 + 1:
                        raise ValueError(f"Unexpected BDF bitmap row U+{encoding:04X}")
                    rows.append(bytes.fromhex(row[:-1].decode("ascii")))
                if 0 <= encoding <= 0x10FFFF:
                    glyphs[encoding] = (offset, advance, width, height, x, y, b"".join(rows))
    return glyphs


def builtin_codepoints(catalog_dir, minimal, firmware_only=False):
    points = set(range(0x20, 0x7F))
    points.update((0x25A1, 0xFFFD))
    for catalog in discover_catalogs(catalog_dir):
        if firmware_only and catalog.scope != "firmware":
            continue
        if minimal and catalog.directory.parent.name not in ("locale", "updater"):
            continue
        for language in catalog.languages.values():
            if language.tag not in (DEFAULT_LANGUAGE, CHINESE):
                continue
            for key, text in language.messages.items():
                if minimal and not key.startswith(("Common", "Gui", "Language", "Updater")):
                    continue
                points.update(ord(char) for char in text if ord(char) >= 0x80)
            points.update(ord(char) for char in language.name if ord(char) >= 0x80)
    return points


def array_lines(items, width=12):
    values = list(items)
    for index in range(0, len(values), width):
        yield "    " + ", ".join(values[index : index + width]) + ","


def pack_bitmap(width, height, bitmap):
    row_bytes = (width + 7) // 8
    packed = 0
    for row in range(height):
        row_data = bitmap[row * row_bytes : (row + 1) * row_bytes]
        pixels = int.from_bytes(row_data, "big") >> (row_bytes * 8 - width)
        packed = (packed << width) | pixels
    bits = width * height
    byte_count = (bits + 7) // 8
    return (packed << (byte_count * 8 - bits)).to_bytes(byte_count, "big")


def crop_glyph(advance, width, height, x, y, bitmap):
    """Trim empty outer rows and columns while preserving rendered pixel positions."""
    if not width or not height:
        return advance, 0, 0, 0, 0, b""
    row_bytes = (width + 7) // 8
    rows = [
        int.from_bytes(bitmap[row * row_bytes : (row + 1) * row_bytes], "big")
        >> (row_bytes * 8 - width)
        for row in range(height)
    ]
    top = 0
    while top < height and rows[top] == 0:
        top += 1
    if top == height:
        return advance, 0, 0, 0, 0, b""
    bottom = 0
    while bottom < height - top and rows[height - 1 - bottom] == 0:
        bottom += 1
    rows = rows[top : height - bottom]
    new_height = len(rows)
    mask = 0
    for pixels in rows:
        mask |= pixels
    right = 0
    while (mask & 1) == 0:
        mask >>= 1
        right += 1
    new_width = mask.bit_length()
    left = width - right - new_width
    new_row_bytes = (new_width + 7) // 8
    cropped = bytearray()
    for pixels in rows:
        cropped.extend(((pixels >> right) << (new_row_bytes * 8 - new_width)).to_bytes(new_row_bytes, "big"))
    return advance, new_width, new_height, x + left, y + bottom, bytes(cropped)


def write_builtin(path, glyphs, codepoints):
    codes = sorted(codepoints & glyphs.keys())
    missing = sorted(codepoints - glyphs.keys())
    if missing:
        print(f"{FONT_BASENAME}: missing glyphs:", " ".join(f"U+{value:04X}" for value in missing))
    cropped = {}
    counts = Counter()
    for code in codes:
        _, advance, width, height, x, y, bitmap = glyphs[code]
        entry = crop_glyph(advance, width, height, x, y, bitmap)
        cropped[code] = entry
        counts[struct.pack("<BBBbb", *entry[:5])] += 1
    default_metrics = counts.most_common(1)[0][0] if counts else bytes((12, 0, 0, 0, 0))
    data = bytearray()
    offsets = []
    records = {}
    metrics = {default_metrics: 0}
    for code in codes:
        advance, width, height, x, y, bitmap = cropped[code]
        metrics_record = struct.pack("<BBBbb", advance, width, height, x, y)
        metrics_index = metrics.setdefault(metrics_record, len(metrics))
        if metrics_index > 255:
            raise ValueError("The built-in glyph metrics exceed the one-byte index")
        # The offset marks the common full-width cell in its high bit.
        # These records start directly with pixels.
        pixels = pack_bitmap(width, height, bitmap)
        record = bytes([metrics_index]) + pixels
        if record not in records:
            offset = len(data)
            if offset >= 0x8000:
                raise ValueError("The built-in glyph cache exceeds its 15-bit index capacity")
            records[record] = offset if metrics_index else offset | 0x8000
            data.extend(record if metrics_index else pixels)
        offsets.append(records[record])
    if len(data) > 0x8000:
        raise ValueError("The built-in glyph cache exceeds its 15-bit index capacity")

    # Adjacent glyphs share the high bytes of their Unicode codepoint.
    # Keep an end index per occupied page and only one byte per glyph.
    pages = {}
    for index, code in enumerate(codes, 1):
        pages[code >> 8] = index
    if len(codes) > 0xFFFF:
        raise ValueError("The built-in glyph count exceeds its 16-bit index capacity")

    lines = [
        "/* Generated from FusionPixel12 BDF. */",
        "#include <stdint.h>",
        "#include <stddef.h>",
        "#include <gui/unicode_font.h>",
        "const UnicodeFontPage unicode_font_builtin_pages[] = {",
        *[f"    {{0x{page:X}, {end}}}," for page, end in pages.items()],
        "};",
        "const uint8_t unicode_font_builtin_codes[] = {",
        *array_lines((f"0x{code & 0xFF:02X}" for code in codes)),
        "};",
        "const uint16_t unicode_font_builtin_offsets[] = {",
        *array_lines(map(str, offsets)),
        "};",
        "const uint8_t unicode_font_builtin_metrics[] = {",
        *array_lines((f"0x{byte:02X}" for record in metrics for byte in record)),
        "};",
        "const uint8_t unicode_font_builtin_data[] = {",
        *array_lines((f"0x{byte:02X}" for byte in data)),
        "};",
        f"const size_t unicode_font_builtin_page_count = {len(pages)};",
        "",
    ]
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("\n".join(lines), encoding="ascii")


def write_index(path, font, glyphs):
    codes = sorted(glyphs)
    data = bytearray(len(codes) * INDEX_ENTRY.size)
    for idx, code in enumerate(codes):
        offset, advance, width, height, x, y, _ = glyphs[code]
        INDEX_ENTRY.pack_into(
            data, idx * INDEX_ENTRY.size, code, offset, advance, width, height, x, y
        )
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("wb") as index:
        index.write(struct.pack("<4sII", INDEX_MAGIC, font.stat().st_size, len(codes)))
        index.write(data)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--font", type=Path, required=True)
    parser.add_argument("--catalog-dir", type=Path, required=True)
    parser.add_argument("--output-c", type=Path, required=True)
    parser.add_argument("--sd-directory", type=Path)
    parser.add_argument("--minimal", action="store_true")
    parser.add_argument("--firmware-only", action="store_true", help="embed only firmware catalog glyphs")
    args = parser.parse_args()
    glyphs = read_bdf(args.font)
    write_builtin(args.output_c, glyphs, builtin_codepoints(args.catalog_dir, args.minimal, args.firmware_only))
    if args.sd_directory:
        args.sd_directory.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(args.font, args.sd_directory / f"{FONT_BASENAME}.bdf")
        write_index(args.sd_directory / f"{FONT_BASENAME}.idx", args.font, glyphs)


if __name__ == "__main__":
    main()
