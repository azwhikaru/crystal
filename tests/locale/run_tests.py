#!/usr/bin/env python3
"""Unified automated test runner for localization C, Python, and parity suites."""
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
TESTS_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(REPO_ROOT / "scripts"))

import generate_locale_catalog
import generate_unicode_font
import locale_pack
import locale_resources


def find_host_cc():
    env_cc = os.environ.get("HOST_CC")
    if env_cc:
        return env_cc, False
    for name in ("gcc", "clang"):
        p = shutil.which(name)
        if p:
            return p, True
    cygwin_gcc = Path("/mnt/d/Cygwin64/bin/gcc.exe")
    if cygwin_gcc.exists():
        return str(cygwin_gcc), False
    raise RuntimeError("No host C compiler found (set HOST_CC or install gcc/clang)")


def cc_path(cc, path, stage_dir=None):
    p = Path(path).resolve()
    s = str(p)
    if cc.endswith(".exe"):
        if s.startswith("/mnt/") and len(s) > 6 and s[6] == "/":
            return f"{s[5].upper()}:{s[6:]}"
        if stage_dir is not None:
            dst = stage_dir / p.name
            if p.is_dir():
                if dst.exists():
                    shutil.rmtree(dst)
                shutil.copytree(p, dst)
            else:
                dst.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(p, dst)
            ds = str(dst.resolve())
            return f"{ds[5].upper()}:{ds[6:]}"
    return s


def can_link_sanitizers(cc, tmp):
    src = tmp / "san_probe.c"
    exe = tmp / "san_probe"
    src.write_text("int main(void){return 0;}\n", encoding="utf-8")
    r = subprocess.run(
        [cc, "-fsanitize=address,undefined", str(src), "-o", str(exe)],
        capture_output=True,
    )
    return r.returncode == 0


def c_escape(s):
    out = ['"']
    for b in s.encode("utf-8"):
        if b == ord("\\"):
            out.append("\\\\")
        elif b == ord('"'):
            out.append('\\"')
        elif b == ord("\n"):
            out.append("\\n")
        elif 0x20 <= b <= 0x7E:
            out.append(chr(b))
        else:
            out.append(f'\\x{b:02x}""')
    out.append('"')
    return "".join(out)


def generate_fixtures(work):
    gen = work / "gen"
    sd = work / "sd"
    for d in (
        gen,
        sd / "int",
        sd / "ext/locales/fonts",
        sd / "ext/fonts",
        sd / "ext/apps_assets/test_app/locales",
    ):
        d.mkdir(parents=True, exist_ok=True)

    catalog = locale_pack.firmware_catalog(REPO_ROOT)
    generate_locale_catalog.write_catalog(catalog, gen / "locale_catalog.c")
    generate_locale_catalog.write_legacy(gen / "locale_legacy.h", catalog)
    locale_pack.write_ids(gen / "locale_ids.h", catalog.default)
    zh_msgs = catalog.languages.get(locale_resources.CHINESE)
    zh_map = zh_msgs.messages if zh_msgs else {}
    cat_ref_lines = [
        "#pragma once",
        "#include <stdint.h>",
        "typedef struct { uint32_t id; const char* en; const char* zh; } CatalogRef;",
        "static const CatalogRef CATALOG_REFS[] = {",
    ]
    for key in sorted(catalog.default.keys()):
        mid = locale_resources.message_id(key)
        en_s = c_escape(catalog.default[key])
        zh_v = zh_map.get(key)
        zh_s = "NULL" if zh_v is None else c_escape(zh_v)
        cat_ref_lines.append(f"    {{0x{mid:08X}u, {en_s}, {zh_s}}},")
    cat_ref_lines.append("};")
    (gen / "catalog_refs.h").write_text("\n".join(cat_ref_lines) + "\n", encoding="utf-8")

    bdf = REPO_ROOT / "assets/fonts/FusionPixel12.bdf"
    glyphs = generate_unicode_font.read_bdf(bdf)
    builtin_cps = generate_unicode_font.builtin_codepoints(
        REPO_ROOT, minimal=False, firmware_only=True
    )
    generate_unicode_font.write_builtin(gen / "unicode_font_data.c", glyphs, builtin_cps)
    shutil.copyfile(bdf, sd / "ext/fonts/FusionPixel12.bdf")
    generate_unicode_font.write_index(sd / "ext/fonts/FusionPixel12.idx", bdf, glyphs)

    # Emit exact reference cropped bitmaps for all built-in glyphs for pixel-for-pixel check
    ref_lines = [
        "#pragma once",
        "#include <stdint.h>",
        "#include <stddef.h>",
        "typedef struct { uint32_t cp; uint8_t adv, w, h; int8_t x, y; uint8_t len; uint8_t bm[48]; } BuiltinRef;",
        "static const BuiltinRef BUILTIN_REFS[] = {",
    ]
    for cp in sorted(builtin_cps & glyphs.keys()):
        _, adv, w, h, x, y, bm = glyphs[cp]
        adv, w, h, x, y, bm = generate_unicode_font.crop_glyph(adv, w, h, x, y, bm)
        # Apply same clamp as unicode_font_get_glyph
        if w:
            x = max(0, x)
            adv = max(adv, min(255, x + w))
        bm_hex = ", ".join(f"0x{b:02X}" for b in bm)
        ref_lines.append(
            f"    {{0x{cp:X}u, {adv}, {w}, {h}, {x}, {y}, {len(bm)}, {{{bm_hex}}}}},"
        )
    ref_lines.append("};")
    (gen / "builtin_refs.h").write_text("\n".join(ref_lines) + "\n", encoding="utf-8")

    fw_fr = locale_resources.LanguageCatalog("fr-FR", "Français", {"CommonBack": "Retour"})
    locale_pack.write_pack(sd / "ext/locales/fr-FR.l10n", 0, fw_fr)

    app_src = work / "app_locales"
    app_src.mkdir(parents=True, exist_ok=True)
    (app_src / "catalog.json").write_text(json.dumps({"scope": "app"}), encoding="utf-8")
    (app_src / "en-US.json").write_text(
        json.dumps(
            {
                "language": "en-US",
                "name": "English",
                "messages": {
                    "Hello": "Hello!",
                    "Fmt": "Value: %u (%s)",
                    "Fallback": "Fallback EN",
                    "Long": "L" * 500,
                },
            }
        ),
        encoding="utf-8",
    )
    (app_src / "fr-FR.json").write_text(
        json.dumps(
            {
                "language": "fr-FR",
                "name": "Français",
                "messages": {
                    "Hello": "Bonjour !",
                    "Fmt": "Valeur : %u (%s)",
                    "Long": "L" * 500,
                },
            }
        ),
        encoding="utf-8",
    )
    locale_pack.write_app(
        app_src,
        "test_app",
        sd / "ext/apps_assets/test_app",
        gen / "test_app_ids.h",
    )

    tag_cases = [
        ("en-US", True, "en-US"),
        ("en-us", True, "en-US"),
        ("en_us", False, ""),
        ("ZH-hans-sg", True, "zh-Hans-SG"),
        ("zh-CN", True, "zh-CN"),
        ("fr-FR", True, "fr-FR"),
        ("en-X-CUSTOM", True, "en-x-custom"),
        ("en-A-FOO-Bar", True, "en-a-foo-bar"),
        ("sr-Latn-RS", True, "sr-Latn-RS"),
        ("a", False, ""),
        ("en-123456789", False, ""),
        ("en--US", False, ""),
        ("en-", False, ""),
        ("123-US", False, ""),
        ("", False, ""),
    ]
    fmt_cases = [
        "",
        "plain text",
        "100%% done",
        "Found %u files",
        "%2$s: %1$d",
        "float %+08.2f and %lld",
        "ptr %p char %c",
        "unknown %q literal",
        "trailing %",
        "style \x1b#bold\x1b*inv\x1b!br\x1bc\x1br",
        "mixed %u \x1b#hi",
        "你好 %s 世界",
        "a {0} b",
        "a {1} b {0}",
        "a {0} b {1}",
        "{0} {0} {9}",
        "{{0}} literal",
        "}} literal {{",
        "{0} and {{1}} and %u \x1b#x",
        "unclosed {0",
        "non-digit {a}",
        "{10} multi-digit",
        "中文 {0} {2} 测试 {1}",
        "all {0}{1}{2}{3}{4}{5}{6}{7}{8}{9}",
        "rev {9}{8}{7}{6}{5}{4}{3}{2}{1}{0}",
    ]
    lines = [
        "#pragma once",
        "typedef struct { const char* in; bool ok; const char* out; } PyTagCase;",
        "static const PyTagCase PY_TAGS[] = {",
    ]
    for raw, ok, canon in tag_cases:
        lines.append(f'    {{{c_escape(raw)}, {"true" if ok else "false"}, {c_escape(canon)}}},')
    lines.append("};")
    lines.append("typedef struct { const char* text; uint32_t sig; } PyFmtCase;")
    lines.append("static const PyFmtCase PY_FMTS[] = {")
    for s in fmt_cases:
        sig = locale_resources.format_signature(s)
        lines.append(f"    {{{c_escape(s)}, 0x{sig:08X}u}},")
    lines.append("};")
    (gen / "parity.h").write_text("\n".join(lines) + "\n", encoding="utf-8")
    return gen, sd


def main():
    host_only = "--host-only" in sys.argv
    if not host_only:
        print("1/3 Running scripts/check_locale.py ...", flush=True)
        subprocess.check_call([sys.executable, str(REPO_ROOT / "scripts/check_locale.py")])

        print("2/3 Running tests/locale/test_locale_tools.py ...", flush=True)
        subprocess.check_call(
            [sys.executable, "-m", "unittest", "discover", "-s", str(TESTS_DIR), "-p", "test_*.py", "-v"]
        )

    print("3/3 Running Host C + C-vs-Python parity suite ...", flush=True)
    cc, try_san = find_host_cc()
    # Keep temp dir under /mnt/c if invoking Windows/Cygwin gcc.exe so paths resolve cleanly.
    tmp_base = "/mnt/c/Windows/Temp" if cc.endswith(".exe") else None
    with tempfile.TemporaryDirectory(prefix="flipper_locale_test_", dir=tmp_base) as td:
        work = Path(td)
        gen, sd = generate_fixtures(work)
        use_san = try_san and can_link_sanitizers(cc, work)
        flags = [
            "-std=c17", "-g", "-O1", "-Wall", "-Wextra", "-Werror",
            "-Wno-unused-function", "-D_POSIX_C_SOURCE=200809L",
        ]
        if use_san:
            flags += ["-fsanitize=address,undefined", "-fno-omit-frame-pointer"]
            print(f"    Compiler: {cc} (ASan + UBSan enabled)", flush=True)
        else:
            flags += ["-fstack-protector-strong"]
            print(f"    Compiler: {cc} (-fstack-protector-strong; ASan unavailable)", flush=True)

        exe_ext = ".exe" if cc.endswith(".exe") else ""
        test_main = work / f"test_locale_host{exe_ext}"
        test_parity = work / f"test_format_parity{exe_ext}"

        # When using Windows/Cygwin gcc.exe from WSL, mirror relative repo tree under work/repo_mirror
        # so relative #includes inside mock_inc resolve identically.
        inc_dir = TESTS_DIR / "mock_inc"
        repo_base = REPO_ROOT
        if cc.endswith(".exe") and not str(REPO_ROOT).startswith("/mnt/"):
            mirror = work / "repo_mirror"
            for rel in (
                "tests/locale",
                "lib/toolbox",
                "applications/services/locale",
                "applications/services/gui",
            ):
                shutil.copytree(REPO_ROOT / rel, mirror / rel, dirs_exist_ok=True)
            repo_base = mirror
            inc_dir = mirror / "tests/locale/mock_inc"

        tdir_use = repo_base / "tests/locale"
        cmd_main = [
            cc, *flags,
            "-I", cc_path(cc, inc_dir),
            "-I", cc_path(cc, gen),
            cc_path(cc, tdir_use / "test_locale_host.c"),
            cc_path(cc, repo_base / "lib/toolbox/utf8.c"),
            cc_path(cc, repo_base / "applications/services/locale/locale_pack.c"),
            cc_path(cc, repo_base / "applications/services/locale/locale_resource.c"),
            cc_path(cc, repo_base / "applications/services/locale/locale.c"),
            cc_path(cc, repo_base / "applications/services/gui/unicode_font.c"),
            cc_path(cc, gen / "locale_catalog.c"),
            cc_path(cc, gen / "unicode_font_data.c"),
            "-o", cc_path(cc, test_main),
        ]
        subprocess.check_call(cmd_main)
        sd_arg = cc_path(cc, sd)
        res = subprocess.run([str(test_main), sd_arg], capture_output=True, text=True)
        print(res.stdout, end="", flush=True)
        if res.stderr:
            print(res.stderr, end="", file=sys.stderr, flush=True)
        if res.returncode != 0 or "HOST C TESTS PASSED!" not in res.stdout:
            raise RuntimeError(f"test_locale_host failed (rc={res.returncode})")
        for mode in ("save_ab", "recover_a", "reset_en"):
            res = subprocess.run([str(test_main), sd_arg, mode], capture_output=True, text=True)
            print(res.stdout, end="", flush=True)
            if res.stderr:
                print(res.stderr, end="", file=sys.stderr, flush=True)
            expected = f"DUAL-SLOT BOOT MODE '{mode}' PASSED!"
            if res.returncode != 0 or expected not in res.stdout:
                raise RuntimeError(f"test_locale_host {mode} failed (rc={res.returncode})")

        cmd_parity = [
            cc, *flags,
            "-I", cc_path(cc, inc_dir),
            "-I", cc_path(cc, gen),
            "-I", cc_path(cc, repo_base / "applications/services/locale"),
            cc_path(cc, tdir_use / "test_format_parity.c"),
            cc_path(cc, repo_base / "lib/toolbox/utf8.c"),
            "-o", cc_path(cc, test_parity),
        ]
        subprocess.check_call(cmd_parity)
        res = subprocess.run([str(test_parity)], capture_output=True, text=True)
        print(res.stdout, end="", flush=True)
        if res.stderr:
            print(res.stderr, end="", file=sys.stderr, flush=True)
        if res.returncode != 0 or "C-VS-PYTHON FORMAT SIGNATURE PARITY PASSED!" not in res.stdout:
            raise RuntimeError(f"test_format_parity failed (rc={res.returncode})")

    print("ALL LOCALE TESTS PASSED!", flush=True)


if __name__ == "__main__":
    main()
