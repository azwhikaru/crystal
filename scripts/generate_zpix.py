#!/usr/bin/env python3
"""Index the original Zpix BDF and embed the glyphs needed without an SD card."""

import argparse
import shutil
import struct
from pathlib import Path

from locale_resources import CHINESE, DEFAULT_LANGUAGE, discover_catalogs

INDEX_MAGIC = b"ZPX1"
DEFAULT_METRICS = bytes((12, 11, 11, 0, 255))
INDEX_ENTRY = struct.Struct("<IBBBbb3x")
EXTRA_CHARACTERS = (
    "你好世界汉化汉字中文测试文件目录设置简体繁體日本語かなカナ"
    "零一二三四五六七八九十年月日时分秒星期"
)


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
    if not minimal:
        points.update(range(0xA0, 0x100))
        points.update(map(ord, EXTRA_CHARACTERS))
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


def write_builtin(path, glyphs, codepoints):
    codes = sorted(codepoints & glyphs.keys())
    missing = sorted(codepoints - glyphs.keys())
    if missing:
        print("Zpix: missing glyphs:", " ".join(f"U+{value:04X}" for value in missing))
    data = bytearray()
    offsets = []
    records = {}
    metrics = {DEFAULT_METRICS: 0}
    for code in codes:
        _, advance, width, height, x, y, bitmap = glyphs[code]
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
        "/* Generated from the original Zpix BDF. */",
        "#include <stdint.h>",
        "#include <stddef.h>",
        "#include <gui/zpix.h>",
        "const ZpixPage zpix_builtin_pages[] = {",
        *[f"    {{0x{page:X}, {end}}}," for page, end in pages.items()],
        "};",
        "const uint8_t zpix_builtin_codes[] = {",
        *array_lines((f"0x{code & 0xFF:02X}" for code in codes)),
        "};",
        "const uint16_t zpix_builtin_offsets[] = {",
        *array_lines(map(str, offsets)),
        "};",
        "const uint8_t zpix_builtin_metrics[] = {",
        *array_lines((f"0x{byte:02X}" for record in metrics for byte in record)),
        "};",
        "const uint8_t zpix_builtin_data[] = {",
        *array_lines((f"0x{byte:02X}" for byte in data)),
        "};",
        f"const size_t zpix_builtin_page_count = {len(pages)};",
        "",
    ]
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("\n".join(lines), encoding="ascii")


def write_index(path, font, glyphs):
    count = max(glyphs) + 1
    data = bytearray(count * INDEX_ENTRY.size)
    for code, (offset, advance, width, height, x, y, _) in glyphs.items():
        INDEX_ENTRY.pack_into(data, code * INDEX_ENTRY.size, offset, advance, width, height, x, y)
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("wb") as index:
        index.write(struct.pack("<4sII", INDEX_MAGIC, font.stat().st_size, count))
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
        shutil.copyfile(args.font, args.sd_directory / "Zpix.bdf")
        write_index(args.sd_directory / "Zpix.idx", args.font, glyphs)


if __name__ == "__main__":
    main()
