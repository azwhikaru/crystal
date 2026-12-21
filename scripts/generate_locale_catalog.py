#!/usr/bin/env python3
"""Generate the flash-resident compressed fallback catalog and updater resource literals."""
import argparse
from collections import Counter
import heapq
from pathlib import Path

from locale_pack import write_ids
from locale_resources import CHINESE, c_literal, discover_catalogs, merge_catalogs, message_id

CATALOG_BLOCK_SIZE = 16
BUILTIN_TEXT_CAP = 128
SYM_END = 0x0000
SYM_MISSING = 0x0001


def write_legacy(path, catalog):
    chinese = catalog.languages.get(CHINESE)
    translations = chinese.messages if chinese else {}
    lines = ["#pragma once", "", "/* Generated from UTF-8 locale catalogs. */"]
    for key, value in sorted(catalog.default.items()):
        lines.append(f"#define L10N_MSG_{key} {{{c_literal(value)}, {c_literal(translations.get(key))}}}")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def _build_canonical_huffman(freq, max_len=15):
    """Build canonical Huffman tables for BMP codepoint symbols (length <= max_len)."""
    items = sorted(freq.items())
    if len(items) == 1:
        sym = items[0][0]
        return [1], [sym], {sym: (0, 1)}
    heap = [[w, [sym, 0]] for sym, w in items]
    heapq.heapify(heap)
    while len(heap) > 1:
        lo = heapq.heappop(heap)
        hi = heapq.heappop(heap)
        for pair in lo[1:]:
            pair[1] += 1
        for pair in hi[1:]:
            pair[1] += 1
        heapq.heappush(heap, [lo[0] + hi[0]] + lo[1:] + hi[1:])
    lengths = {sym: length for sym, length in heap[0][1:]}
    if max(lengths.values()) > max_len:
        ordered = sorted(freq.keys(), key=lambda s: (-freq[s], s))
        for s in ordered:
            lengths[s] = min(max_len, max(1, lengths[s]))
        while sum(1 << (max_len - l) for l in lengths.values()) > (1 << max_len):
            for s in reversed(ordered):
                if lengths[s] < max_len:
                    lengths[s] += 1
                    break
    actual_max = max(lengths.values())
    counts = [sum(1 for l in lengths.values() if l == k) for k in range(1, actual_max + 1)]
    syms = sorted(freq.keys(), key=lambda s: (lengths[s], s))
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


def _encode_text_syms(text):
    utf8_len = len(text.encode("utf-8"))
    if utf8_len >= BUILTIN_TEXT_CAP:
        raise ValueError(
            f"Firmware locale string exceeds LOCALE_BUILTIN_TEXT_CAP ({BUILTIN_TEXT_CAP - 1} B): {text!r}"
        )
    syms = []
    for ch in text:
        cp = ord(ch)
        if cp == SYM_END or cp == SYM_MISSING or cp > 0xFFFF:
            raise ValueError(f"Unsupported firmware catalog codepoint U+{cp:04X} in {text!r}")
        syms.append(cp)
    syms.append(SYM_END)
    return syms


def _hex_lines(data, width=16):
    for i in range(0, len(data), width):
        yield "    " + ", ".join(f"0x{byte:02X}" for byte in data[i : i + width]) + ","


def _u16_lines(values, width=12):
    for i in range(0, len(values), width):
        yield "    " + ", ".join(f"0x{v:04X}" for v in values[i : i + width]) + ","


def _u32_lines(values, width=8):
    for i in range(0, len(values), width):
        yield "    " + ", ".join(f"0x{v:08X}" for v in values[i : i + width]) + ","


def write_catalog(catalog, output_c):
    chinese = catalog.languages.get(CHINESE)
    translations = chinese.messages if chinese else {}
    rows = sorted(
        (message_id(key), en, translations.get(key))
        for key, en in catalog.default.items()
    )
    entries_syms = []
    freq = Counter()
    raw_bytes = 0
    for _, en, zh in rows:
        en_syms = _encode_text_syms(en)
        raw_bytes += len(en.encode("utf-8")) + 1
        if zh is None:
            zh_syms = [SYM_MISSING, SYM_END]
        elif zh == en:
            zh_syms = [SYM_END]
        else:
            zh_syms = _encode_text_syms(zh)
            raw_bytes += len(zh.encode("utf-8")) + 1
        combined = en_syms + zh_syms
        entries_syms.append(combined)
        freq.update(combined)

    counts, syms, codes = _build_canonical_huffman(freq, max_len=15)
    max_len = len(counts)

    stream = bytearray()
    block_offsets = []
    for block_start in range(0, len(entries_syms), CATALOG_BLOCK_SIZE):
        block_offsets.append(len(stream))
        cur = 0
        nbits = 0
        for entry in entries_syms[block_start : block_start + CATALOG_BLOCK_SIZE]:
            for sym in entry:
                code, length = codes[sym]
                for shift in range(length - 1, -1, -1):
                    cur = (cur << 1) | ((code >> shift) & 1)
                    nbits += 1
                    if nbits == 8:
                        stream.append(cur)
                        cur = 0
                        nbits = 0
        if nbits:
            stream.append(cur << (8 - nbits))
    block_offsets.append(len(stream))

    if len(stream) >= 0xFFFF:
        raise ValueError(f"Compressed locale stream exceeds uint16 offset limit: {len(stream)}")

    ids = [identifier for identifier, _, _ in rows]
    lines = [
        "/* Generated from the firmware locale resources (Block-16 canonical Unicode-char Huffman). */",
        "#include <locale/locale_catalog_i.h>",
        f"const size_t locale_catalog_count = {len(rows)};",
        f"const uint8_t locale_catalog_huff_max_len = {max_len};",
        "const uint32_t locale_catalog_ids[] = {",
        *_u32_lines(ids),
        "};",
        "const uint16_t locale_catalog_blocks[] = {",
        *_u16_lines(block_offsets),
        "};",
        "const uint16_t locale_catalog_huff_counts[] = {",
        *_u16_lines(counts),
        "};",
        "const uint16_t locale_catalog_huff_syms[] = {",
        *_u16_lines(syms),
        "};",
        "const uint8_t locale_catalog_data[] = {",
        *_hex_lines(stream),
        "};",
        "",
    ]
    output_c.parent.mkdir(parents=True, exist_ok=True)
    output_c.write_text("\n".join(lines), encoding="ascii")
    total = (
        len(ids) * 4
        + len(block_offsets) * 2
        + len(counts) * 2
        + len(syms) * 2
        + len(stream)
    )
    print(
        f"Locale: {len(rows)} IDs, {len(syms)} symbols, max_len={max_len}, "
        f"{len(block_offsets) - 1} blocks, {len(stream)} B stream, {total} B total "
        f"(raw={raw_bytes} B)"
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, required=True)
    parser.add_argument("--output-header", type=Path)
    parser.add_argument("--output-c", type=Path)
    parser.add_argument("--output-legacy", type=Path, required=True)
    args = parser.parse_args()
    catalogs = discover_catalogs(args.root)
    catalog = merge_catalogs(c for c in catalogs if c.scope == "firmware")
    write_legacy(args.output_legacy, catalog)
    if args.output_header:
        write_ids(args.output_header, catalog.default)
    if args.output_c:
        write_catalog(catalog, args.output_c)


if __name__ == "__main__":
    main()
