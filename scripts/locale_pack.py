#!/usr/bin/env python3
"""Build portable, indexed locale packs without a runtime JSON parser."""
import argparse
import json
import struct
import tempfile
import zlib
from pathlib import Path

from locale_resources import (
    CHINESE, DEFAULT_LANGUAGE, canonical_tag, discover_catalogs, domain_id,
    format_signature, merge_catalogs, message_id, read_catalog, read_language_file,
    validate_translation,
)

MAGIC = b"L10N"
VERSION = 1
HEADER = struct.Struct("<4sHHIIII32s48s")
ENTRY = struct.Struct("<IIHHI")
MAX_SLOTS = 65536
MAX_PROBES = 64
APP_NAME_KEY = "AppName"
APP_NAME_MAGIC = b"FNM1"
APP_NAME_MAX_BYTES = 95
APP_NAMES_SECTION_MAX_BYTES = 8192


def write_pack(path, domain, language):
    messages = language.messages
    slots = 2
    while slots < len(messages) * 2:
        slots *= 2

    strings = bytearray()
    offsets = {}
    records = []
    for key, value in sorted(messages.items(), key=lambda item: message_id(item[0])):
        text = value.encode("utf-8") + b"\0"
        if text not in offsets:
            offsets[text] = len(strings)
            strings.extend(text)
        records.append((message_id(key), offsets[text], len(text), zlib.crc32(text) & 0xFFFFFFFF))

    # Rare clusters of hash IDs must not make an otherwise valid resource
    # catalog unbuildable. Enlarge its on-disk table without increasing RAM.
    while slots <= MAX_SLOTS:
        table = [None] * slots
        data_start = HEADER.size + slots * ENTRY.size
        for identifier, offset, length, checksum in records:
            index = identifier & (slots - 1)
            for _ in range(MAX_PROBES):
                if table[index] is None:
                    table[index] = (identifier, data_start + offset, length, 0, checksum)
                    break
                index = (index + 1) & (slots - 1)
            else:
                break
        else:
            break
        slots *= 2
    else:
        raise ValueError(f"{path}: resource index exceeds the maximum probe or slot budget")

    header = HEADER.pack(
        MAGIC, VERSION, HEADER.size, domain, slots, len(messages), data_start + len(strings),
        language.tag.encode("ascii"), language.name.encode("utf-8")
    )
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("wb") as output:
        output.write(header)
        for entry in table:
            output.write(ENTRY.pack(*(entry or (0, 0, 0, 0, 0))))
        output.write(strings)


def write_ids(path, messages, domain=None):
    lines = ["#pragma once", "", "#include <stdint.h>", ""]
    if domain is not None:
        lines.append(f"#define LOCALE_APP_DOMAIN UINT32_C(0x{domain:08X})")
    for key, text in sorted(messages.items()):
        lines.append(f"#define L10N_ID_{key} UINT32_C(0x{message_id(key):08X})")
        lines.append(f"#define L10N_SIG_{key} UINT32_C(0x{format_signature(text):08X})")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("\n".join(lines) + "\n", encoding="ascii")


def app_display_names(catalog):
    """Serialize optional launcher names independently of the UI packs."""
    if APP_NAME_KEY not in catalog.default:
        return b""

    data = bytearray(APP_NAME_MAGIC)
    for tag, language in sorted(catalog.languages.items()):
        if APP_NAME_KEY not in language.messages:
            continue
        name = language.messages[APP_NAME_KEY]
        encoded = name.encode("utf-8")
        if (not encoded or len(encoded) > APP_NAME_MAX_BYTES or name.strip() != name
                or any(ord(char) < 32 or ord(char) == 127 for char in name)):
            raise ValueError(f"{tag}: {APP_NAME_KEY} must be a single line of 1-95 UTF-8 bytes")
        code = tag.encode("ascii")
        data.extend((len(code) + 1, len(encoded) + 1))
        data.extend(code + b"\0" + encoded + b"\0")
    if len(data) > APP_NAMES_SECTION_MAX_BYTES:
        raise ValueError(f"display names section exceeds {APP_NAMES_SECTION_MAX_BYTES} bytes")
    return bytes(data)


def write_app(directory, domain, output, header, display_names=None):
    catalog = read_catalog(directory)
    if catalog.scope != "app":
        raise ValueError(f"{directory}: app catalogs must use app scope")
    identifier = domain_id(domain)
    if identifier == 0:
        raise ValueError("system is reserved for firmware resources")
    names = app_display_names(catalog)
    if display_names is not None:
        display_names.parent.mkdir(parents=True, exist_ok=True)
        display_names.write_bytes(names)
    write_ids(header, catalog.default, identifier)
    pack_dir = output / "locales"
    pack_dir.mkdir(parents=True, exist_ok=True)
    for previous in pack_dir.glob("*.l10n"):
        if previous.stem not in catalog.languages:
            previous.unlink()
    for tag, language in catalog.languages.items():
        write_pack(pack_dir / f"{tag}.l10n", identifier, language)


def firmware_catalog(root):
    return merge_catalogs(c for c in discover_catalogs(root) if c.scope == "firmware")


def write_system_packs(root, output):
    catalog = firmware_catalog(root)
    translations = {
        tag: language for tag, language in catalog.languages.items()
        if tag not in (DEFAULT_LANGUAGE, CHINESE)
    }
    output.mkdir(parents=True, exist_ok=True)
    for previous in output.glob("*.l10n"):
        if previous.stem not in translations:
            previous.unlink()
    for tag, language in translations.items():
        write_pack(output / f"{tag}.l10n", 0, language)


def export_system_default(root, output):
    catalog = firmware_catalog(root)
    language = catalog.languages[DEFAULT_LANGUAGE]
    document = {"language": language.tag, "name": language.name, "messages": language.messages}
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(document, ensure_ascii=False, indent=2, sort_keys=True) + "\n",
                      encoding="utf-8")


def write_fallback_font(source, language, output):
    from generate_unicode_font import read_bdf, write_index

    tag = canonical_tag(language)
    font_dir = output / "fonts"
    font_dir.mkdir(parents=True, exist_ok=True)
    # BDF byte offsets depend on the exact file bytes. Normalize CRLF before
    # generating the index and publish the validated pair together.
    with tempfile.TemporaryDirectory(dir=font_dir) as directory:
        temporary = Path(directory)
        font = temporary / f"{tag}.bdf"
        index = temporary / f"{tag}.idx"
        font.write_bytes(source.read_bytes().replace(b"\r\n", b"\n"))
        glyphs = read_bdf(font)
        if not glyphs:
            raise ValueError("The fallback font has no Unicode glyphs")
        for codepoint, (_, advance, width, height, x, y, bitmap) in glyphs.items():
            if advance > 24 or height + y > 11 or y < -2 or x < -24 or x > 24:
                raise ValueError(f"U+{codepoint:04X}: glyph does not fit the 12-pixel UI metrics")
        write_index(index, font, glyphs)
        font.replace(font_dir / font.name)
        index.replace(font_dir / index.name)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    app = commands.add_parser("app", help="build all packs and a C ID header for a FAP")
    app.add_argument("--source", type=Path, required=True)
    app.add_argument("--domain", required=True)
    app.add_argument("--output", type=Path, required=True)
    app.add_argument("--header", type=Path, required=True)
    app.add_argument("--display-names", type=Path)
    ids = commands.add_parser("ids", help="build only the ID header for an embedded plugin")
    ids.add_argument("--source", type=Path, required=True)
    ids.add_argument("--domain", required=True)
    ids.add_argument("--header", type=Path, required=True)
    system = commands.add_parser("system", help="build one firmware language pack")
    system.add_argument("--root", type=Path, required=True)
    system.add_argument("--language", required=True)
    system.add_argument("--output", type=Path, required=True)
    system_all = commands.add_parser("system-all", help="build all additional firmware packs")
    system_all.add_argument("--root", type=Path, required=True)
    system_all.add_argument("--output", type=Path, required=True)
    export = commands.add_parser("export-system", help="export the merged English firmware catalog")
    export.add_argument("--root", type=Path, required=True)
    export.add_argument("--output", type=Path, required=True)
    translation = commands.add_parser("translation", help="compile a standalone translation")
    translation.add_argument("--base", type=Path, required=True)
    translation.add_argument("--source", type=Path, required=True)
    translation.add_argument("--domain", default="system")
    translation.add_argument("--output", type=Path, required=True)
    font = commands.add_parser("font", help="compile an optional BDF fallback font")
    font.add_argument("--source", type=Path, required=True)
    font.add_argument("--language", required=True, help="BCP 47 tag or und for a shared fallback")
    font.add_argument("--output", type=Path, required=True, help="directory copied to /ext/locales")
    args = parser.parse_args()
    if args.command == "app":
        write_app(args.source, args.domain, args.output, args.header, args.display_names)
    elif args.command == "ids":
        catalog = read_catalog(args.source)
        if catalog.scope != "app":
            parser.error("embedded plugin catalogs must use app scope")
        identifier = domain_id(args.domain)
        if identifier == 0:
            parser.error("system is reserved for firmware resources")
        write_ids(args.header, catalog.default, identifier)
    elif args.command == "system":
        catalog = firmware_catalog(args.root)
        tag = canonical_tag(args.language)
        if tag not in catalog.languages:
            parser.error(f"no resources for {tag}")
        write_pack(args.output, 0, catalog.languages[tag])
    elif args.command == "system-all":
        write_system_packs(args.root, args.output)
    elif args.command == "export-system":
        export_system_default(args.root, args.output)
    elif args.command == "font":
        write_fallback_font(args.source, args.language, args.output)
    else:
        base = read_language_file(args.base)
        language = read_language_file(args.source)
        if base.tag != DEFAULT_LANGUAGE:
            parser.error("the base must be en-US")
        validate_translation(base.messages, language.messages, args.source)
        write_pack(args.output, domain_id(args.domain), language)


if __name__ == "__main__":
    main()
