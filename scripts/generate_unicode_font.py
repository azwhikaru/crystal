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


def _row_xor_nibbles(width, height, bitmap):
    """Convert a glyph bitmap into 4-bit nibbles of its row-XOR bit stream."""
    row_bytes = (width + 7) // 8
    prev = 0
    bitbuf = 0
    nbits = 0
    nibbles = []
    for row in range(height):
        raw = int.from_bytes(bitmap[row * row_bytes : (row + 1) * row_bytes], "big")
        val = raw >> (row_bytes * 8 - width) if width else 0
        xor_val = val ^ prev
        prev = val
        bitbuf = (bitbuf << width) | xor_val
        nbits += width
        while nbits >= 4:
            nbits -= 4
            nibbles.append((bitbuf >> nbits) & 0xF)
    if nbits:
        nibbles.append((bitbuf << (4 - nbits)) & 0xF)
    return nibbles


def _build_canonical_huffman(freq, max_len=12):
    """Build canonical Huffman tables for 16 nibble symbols (length <= max_len)."""
    import heapq

    full_freq = {s: max(1, freq.get(s, 0)) for s in range(16)}
    heap = [[w, [s, 0]] for s, w in full_freq.items()]
    heapq.heapify(heap)
    while len(heap) > 1:
        lo = heapq.heappop(heap)
        hi = heapq.heappop(heap)
        for pair in lo[1:]:
            pair[1] += 1
        for pair in hi[1:]:
            pair[1] += 1
        heapq.heappush(heap, [lo[0] + hi[0]] + lo[1:] + hi[1:])
    lengths = {s: length for s, length in heap[0][1:]}
    if max(lengths.values()) > max_len:
        ordered = sorted(range(16), key=lambda s: (-full_freq[s], s))
        for s in ordered:
            lengths[s] = min(max_len, max(1, lengths[s]))
        while sum(1 << (max_len - l) for l in lengths.values()) > (1 << max_len):
            for s in reversed(ordered):
                if lengths[s] < max_len:
                    lengths[s] += 1
                    break
    actual_max = max(lengths.values())
    counts = [sum(1 for l in lengths.values() if l == k) for k in range(1, actual_max + 1)]
    syms = sorted(range(16), key=lambda s: (lengths[s], s))
    codes = {}
    code = 0
    idx = 0
    for k in range(1, actual_max + 1):
        for _ in range(counts[k - 1]):
            codes[syms[idx]] = (code, k)
            code += 1
            idx += 1
        code <<= 1
    return counts, syms, codes


class _BitWriter:
    def __init__(self):
        self.buf = bytearray()
        self.cur = 0
        self.nbits = 0

    def write(self, value, nbits):
        for shift in range(nbits - 1, -1, -1):
            self.cur = (self.cur << 1) | ((value >> shift) & 1)
            self.nbits += 1
            if self.nbits == 8:
                self.buf.append(self.cur)
                self.cur = 0
                self.nbits = 0

    def align_byte(self):
        if self.nbits:
            self.buf.append(self.cur << (8 - self.nbits))
            self.cur = 0
            self.nbits = 0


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
    metrics = {default_metrics: 0}
    glyph_records = []
    nibble_freq = Counter()
    for code in codes:
        advance, width, height, x, y, bitmap = cropped[code]
        if width > 24 or height > 16:
            raise ValueError("Built-in glyph exceeds the 24x16 cell buffer")
        metrics_record = struct.pack("<BBBbb", advance, width, height, x, y)
        metrics_index = metrics.setdefault(metrics_record, len(metrics))
        if metrics_index >= 64:
            raise ValueError("The built-in glyph metrics exceed the 6-bit index")
        nibbles = _row_xor_nibbles(width, height, bitmap)
        nibble_freq.update(nibbles)
        glyph_records.append((metrics_index, nibbles))

    huff_counts, huff_syms, huff_codes = _build_canonical_huffman(nibble_freq)

    # Group glyphs into byte-aligned blocks of 8; glyphs inside a block are bit-packed.
    writer = _BitWriter()
    blocks = []
    for index, (metrics_index, nibbles) in enumerate(glyph_records):
        if index % 8 == 0:
            writer.align_byte()
            if len(writer.buf) >= 0x10000:
                raise ValueError("The built-in glyph stream exceeds its 16-bit block index")
            blocks.append(len(writer.buf))
        if metrics_index == 0:
            writer.write(0, 1)
        else:
            writer.write(1, 1)
            writer.write(metrics_index, 6)
        for nib in nibbles:
            code_val, code_len = huff_codes[nib]
            writer.write(code_val, code_len)
    writer.align_byte()
    data = bytes(writer.buf)
    if len(data) >= 0x10000:
        raise ValueError("The built-in glyph stream exceeds its 16-bit block index")

    # Adjacent glyphs share the high bytes of their Unicode codepoint.
    # Keep an end index per occupied page and only one byte per glyph.
    pages = {}
    for index, code in enumerate(codes, 1):
        pages[code >> 8] = index
    if len(codes) > 0xFFFF:
        raise ValueError("The built-in glyph count exceeds its 16-bit index capacity")

    lines = [
        "/* Generated from FusionPixel12 BDF (block-of-8 4-bit row-XOR canonical Huffman). */",
        "#include <stdint.h>",
        "#include <stddef.h>",
        "#include <gui/unicode_font.h>",
        "const UnicodeFontPage unicode_font_builtin_pages[] = {",
        *[f"    {{0x{page:X}, {end}}}," for page, end in pages.items()],
        "};",
        "const uint8_t unicode_font_builtin_codes[] = {",
        *array_lines((f"0x{code & 0xFF:02X}" for code in codes)),
        "};",
        "const uint16_t unicode_font_builtin_blocks[] = {",
        *array_lines(map(str, blocks)),
        "};",
        "const uint8_t unicode_font_builtin_metrics[] = {",
        *array_lines((f"0x{byte:02X}" for record in metrics for byte in record)),
        "};",
        "const uint8_t unicode_font_builtin_huff_counts[] = {",
        "    " + ", ".join(map(str, huff_counts)) + ",",
        "};",
        "const uint8_t unicode_font_builtin_huff_syms[16] = {",
        "    " + ", ".join(map(str, huff_syms)) + ",",
        "};",
        f"const uint8_t unicode_font_builtin_huff_max_len = {len(huff_counts)};",
        "const uint8_t unicode_font_builtin_data[] = {",
        *array_lines((f"0x{byte:02X}" for byte in data)),
        "};",
        f"const size_t unicode_font_builtin_page_count = {len(pages)};",
        "",
    ]
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("\n".join(lines), encoding="ascii")
    print(f"{FONT_BASENAME}: {len(codes)} glyphs, {len(metrics)} metrics, {len(blocks)} blocks, {len(data)} B Huffman stream")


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
