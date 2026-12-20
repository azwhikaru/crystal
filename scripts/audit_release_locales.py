#!/usr/bin/env python3
"""Match the apps on a firmware update's SD card to their localization sources."""

import argparse
import ast
import io
import json
import struct
import sys
import tarfile
import tempfile
from collections import Counter, defaultdict
from contextlib import contextmanager
from dataclasses import dataclass
from pathlib import Path, PurePosixPath

from check_locale import (
    CATALOG, ROOT, check_source, collect_catalogs, native_sources, resources_for, source_files,
)
from locale_pack import app_display_names, write_pack
from locale_resources import CHINESE, domain_id, merge_catalogs, read_catalog
from text_layout_audit import TextLayoutAudit, overflow_counts


@dataclass(frozen=True)
class App:
    manifest: Path
    locales: Path | None
    locale_parent: str | None


def manifest_apps():
    apps = defaultdict(set)
    for path in CATALOG.rglob("application.fam"):
        tree = ast.parse(path.read_text(encoding="utf-8"), filename=str(path))
        for node in ast.walk(tree):
            if not isinstance(node, ast.Call) or not isinstance(node.func, ast.Name):
                continue
            if node.func.id != "App":
                continue
            fields = {
                key.arg: key.value.value for key in node.keywords
                if isinstance(key.value, ast.Constant)
            }
            appid = fields.get("appid")
            if not isinstance(appid, str):
                continue
            locales = fields.get("fap_locales")
            apps[appid].add(App(
                path,
                (path.parent / locales).resolve() if locales else None,
                fields.get("fal_locale_parent"),
            ))
    return apps


@contextmanager
def resource_archive(path):
    with tarfile.open(path) as archive:
        resources = [member for member in archive.getmembers()
                     if member.isfile() and PurePosixPath(member.name).name == "resources.tar.gz"]
        if not resources:
            yield archive
            return
        if len(resources) != 1:
            raise ValueError("the update contains more than one resources.tar.gz")
        with archive.extractfile(resources[0]) as stream:
            with tarfile.open(fileobj=io.BytesIO(stream.read())) as nested:
                yield nested


def scan_manifest(path, catalogs, firmware, layout):
    findings = []
    files = list(native_sources(path.parent))
    for source in files:
        try:
            check_source(source, resources_for(source, catalogs, firmware), findings, layout)
        except (UnicodeError, ValueError) as error:
            findings.append(f"{source.relative_to(ROOT)}: {error}")
    return {"source_files": len(files), "candidates": findings}


def elf_section(content, name):
    header = struct.Struct("<16sHHIIIIIHHHHHH")
    section = struct.Struct("<10I")
    fields = header.unpack_from(content)
    if fields[0][:7] != b"\x7fELF\x01\x01\x01":
        raise ValueError("expected a little-endian 32-bit ELF package")
    table, size, count, strings = fields[6], fields[11], fields[12], fields[13]
    if size != section.size or strings >= count or table + size * count > len(content):
        raise ValueError("invalid ELF section table")
    headers = [section.unpack_from(content, table + i * size) for i in range(count)]
    names_offset, names_size = headers[strings][4:6]
    if names_offset + names_size > len(content):
        raise ValueError("invalid ELF section names")
    names = content[names_offset : names_offset + names_size]
    for fields in headers:
        index, offset, length = fields[0], fields[4], fields[5]
        if names[index:].split(b"\0", 1)[0] != name:
            continue
        if offset + length > len(content):
            raise ValueError("invalid ELF section extent")
        return content[offset : offset + length]
    return b""


def check_embedded_packs(appid, app, binary, workdir, errors, is_fap):
    catalog = read_catalog(app.locales)
    if catalog.scope != "app":
        raise ValueError(f"{app.locales}: expected an app catalog")

    languages = []
    for tag, language in sorted(catalog.languages.items()):
        pack = workdir / f"{tag}.l10n"
        write_pack(pack, domain_id(appid), language)
        if pack.read_bytes() in binary:
            languages.append(tag)
        else:
            errors.append(f"{appid}: packaged {tag} data is missing or stale")
    if is_fap and (expected := app_display_names(catalog)):
        if elf_section(binary, b".fapnames") != expected:
            errors.append(f"{appid}: display-name metadata is missing or stale")
    zh = catalog.languages.get(CHINESE)
    fallback = sorted(catalog.default.keys() - (zh.messages.keys() if zh else set()))
    return {"pack_languages": languages, "zh_cn_fallback_keys": fallback}


def audit(archive_path):
    errors = []
    catalogs, firmware = collect_catalogs(errors)
    layout = TextLayoutAudit(merge_catalogs(c for c in catalogs if c.scope == "firmware"), catalogs)
    for path in source_files(catalogs):
        check_source(path, resources_for(path, catalogs, firmware), [], layout)
    apps = manifest_apps()
    packages = {}
    asset_paths = []
    manifests = {}
    with resource_archive(archive_path) as archive, tempfile.TemporaryDirectory() as temporary:
        root = Path(temporary)
        for member in sorted(archive.getmembers(), key=lambda item: item.name):
            packaged = PurePosixPath(member.name)
            if not member.isfile():
                continue
            suffix = packaged.suffix.lower()
            if suffix not in {".fap", ".fal"}:
                if suffix in {".js", ".png", ".bmp", ".jpg", ".fxbm", ".bm", ".bmx"}:
                    asset_paths.append(packaged.as_posix())
                continue
            package = packaged.as_posix()
            appid = packaged.stem
            candidates = apps[appid]
            if len(candidates) != 1:
                errors.append(f"{package}: expected a unique manifest for {appid}, found {len(candidates)}")
                continue
            app, = candidates
            manifest = app.manifest.relative_to(ROOT).as_posix()
            if manifest not in manifests:
                manifests[manifest] = scan_manifest(app.manifest, catalogs, firmware, layout)
            if package in packages:
                errors.append(f"{package}: duplicate archive entry")
            external = app.manifest.is_relative_to(CATALOG / "external")
            info = {"manifest": manifest, "external": external, "pack_languages": []}
            if app.locale_parent:
                info["locale_parent"] = app.locale_parent
            elif app.locales:
                with archive.extractfile(member) as stream:
                    info.update(check_embedded_packs(
                        appid, app, stream.read(), root, errors, suffix == ".fap"))
            packages[package] = info

    if not packages:
        errors.append("no native apps or plugins found in the resource archive")
    counts = Counter(PurePosixPath(path).suffix.lower() for path in packages)
    summary = {
        "faps": counts[".fap"],
        "fals": counts[".fal"],
        "external_faps": sum(
            path.endswith(".fap") and entry["external"] for path, entry in packages.items()
        ),
        "external_faps_with_zh_cn_pack": sum(
            path.endswith(".fap") and entry["external"] and CHINESE in entry["pack_languages"]
            for path, entry in packages.items()
        ),
        "manifests_with_candidates": sum(bool(row["candidates"]) for row in manifests.values()),
        "candidates": sum(len(row["candidates"]) for row in manifests.values()),
    }
    return {
        "archive": archive_path.name,
        "summary": summary,
        "packages": packages,
        "manifests": manifests,
        "text_layout": layout.report(catalogs),
        "script_and_image_assets": asset_paths,
        "errors": errors,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path, help="firmware update .tgz or resources.tar.gz")
    parser.add_argument("report", type=Path, help="destination for the JSON audit report")
    parser.add_argument(
        "--baseline", type=Path,
        help="fail if raw edge overflow or overfull fixed areas increase compared with a previous report",
    )
    args = parser.parse_args()
    try:
        report = audit(args.archive)
        if args.baseline:
            baseline = json.loads(args.baseline.read_text(encoding="utf-8"))
            if "text_layout" not in baseline:
                raise ValueError("the baseline does not contain a text layout audit")
            added = overflow_counts(report["text_layout"]) - overflow_counts(baseline["text_layout"])
            for (path, function, language, key, result), count in added.items():
                label = f" ({key})" if key else ""
                report["errors"].append(f"{path}: {count} new {result} in {function} [{language}]{label}")
        args.report.write_text(
            json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8"
        )
    except (OSError, SyntaxError, ValueError, tarfile.TarError) as error:
        parser.exit(1, f"{error}\n")
    print(json.dumps({**report["summary"], "text_layout": report["text_layout"]["summary"]}, indent=2))
    for error in report["errors"]:
        print(error, file=sys.stderr)
    return int(bool(report["errors"]))


if __name__ == "__main__":
    raise SystemExit(main())
