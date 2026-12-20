#!/usr/bin/env python3
"""Generate the flash-resident fallback catalog and updater resource literals."""
import argparse
from pathlib import Path

from locale_pack import write_ids
from locale_resources import CHINESE, c_literal, discover_catalogs, merge_catalogs, message_id


def write_legacy(path, catalog):
    chinese = catalog.languages.get(CHINESE)
    translations = chinese.messages if chinese else {}
    lines = ["#pragma once", "", "/* Generated from UTF-8 locale catalogs. */"]
    for key, value in sorted(catalog.default.items()):
        lines.append(f"#define L10N_MSG_{key} {{{c_literal(value)}, {c_literal(translations.get(key))}}}")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def write_catalog(catalog, output_c):
    chinese = catalog.languages.get(CHINESE)
    translations = chinese.messages if chinese else {}
    strings = bytearray(b"\0")
    offsets = {None: 0xFFFF}
    values = set(catalog.default.values()) | set(translations.values())
    encoded = ((value.encode("utf-8") + b"\0", value) for value in values)
    for data, value in sorted(encoded, key=lambda item: (-len(item[0]), item[0])):
        # A complete suffix can share its terminator with an earlier string.
        offset = strings.find(data)
        if offset == -1:
            offset = len(strings)
            strings.extend(data)
        offsets[value] = offset

    rows = sorted(
        (message_id(key), offsets[en], offsets[translations.get(key)])
        for key, en in catalog.default.items()
    )
    if len(strings) >= 0xFFFF:
        raise ValueError("Locale strings exceed the 16-bit flash catalog budget")

    lines = [
        "/* Generated from the firmware locale resources. */",
        "#include <locale/locale_catalog_i.h>",
        "const LocaleCatalogEntry locale_catalog[] = {",
    ]
    lines.extend(f"    {{0x{identifier:08X}, {en}, {zh}}}," for identifier, en, zh in rows)
    lines.extend(("};", f"const size_t locale_catalog_count = {len(rows)};", ""))
    lines.append("const char locale_catalog_strings[] = {")
    for i in range(0, len(strings), 16):
        lines.append("    " + ", ".join(f"0x{byte:02X}" for byte in strings[i : i + 16]) + ",")
    lines.extend(("};", ""))
    output_c.parent.mkdir(parents=True, exist_ok=True)
    output_c.write_text("\n".join(lines), encoding="ascii")
    print(f"Locale: {len(rows)} IDs, {len(strings)} bytes of deduplicated text")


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
