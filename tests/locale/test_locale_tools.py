"""Unit tests for localization Python tooling, UFN2 font index, and static guards."""
import struct
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

REPO_ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO_ROOT / "scripts"))

import check_locale
import generate_unicode_font
import locale_pack
import locale_resources


class LocaleToolsTest(unittest.TestCase):
    def test_tag_normalization(self):
        self.assertEqual(locale_resources.canonical_tag("en-us"), "en-US")
        self.assertEqual(locale_resources.canonical_tag("ZH-hans-sg"), "zh-Hans-SG")
        self.assertEqual(locale_resources.canonical_tag("en-X-CUSTOM"), "en-x-custom")
        self.assertEqual(locale_resources.canonical_tag("en-A-FOO-Bar"), "en-a-foo-bar")
        with self.assertRaises(ValueError):
            locale_resources.canonical_tag("en_us")
        with self.assertRaises(ValueError):
            locale_resources.canonical_tag("en-123456789")

    def test_indexed_placeholders_and_reordering(self):
        base = {"Msg": "Hello {0}, you have {1} items"}
        locale_resources.validate_translation(
            base,
            {"Msg": "你有 {1} 个项目，{0}！"},
            "zh-CN",
        )
        self.assertEqual(
            locale_resources.format_signature("Hello {0}, {1}"),
            locale_resources.format_signature("{1} then {0}"),
        )
        self.assertEqual(locale_resources.indexed_placeholder_mask("{{0}} {{1}}"), 0)
        self.assertEqual(locale_resources.indexed_placeholder_mask("{{0}} {2}"), 1 << 2)
        with self.assertRaises(ValueError):
            locale_resources.validate_translation(base, {"Msg": "Hello {0}"}, "fr-FR")
        with self.assertRaises(ValueError):
            locale_resources.validate_translation(base, {"Msg": "{0} {1} {2}"}, "fr-FR")

    def test_fapnames_size_limit(self):
        langs = {
            "en-US": locale_resources.LanguageCatalog("en-US", "English", {locale_pack.APP_NAME_KEY: "App"}),
        }
        for i in range(150):
            tag = f"x-{i:03d}"
            langs[tag] = locale_resources.LanguageCatalog(tag, tag, {locale_pack.APP_NAME_KEY: "A" * 60})
        catalog = locale_resources.Catalog(Path("."), "app", langs)
        with self.assertRaises(ValueError):
            locale_pack.app_display_names(catalog)

    def test_ufn2_index_format_and_bounds(self):
        bdf = REPO_ROOT / "assets/fonts/FusionPixel12.bdf"
        glyphs = generate_unicode_font.read_bdf(bdf)
        self.assertGreater(len(glyphs), 30000)
        for cp, (_, advance, width, height, x, y, _) in glyphs.items():
            self.assertGreaterEqual(x, 0, f"U+{cp:04X} x={x}")
            self.assertLessEqual(y + height, 10, f"U+{cp:04X} top={y+height}")
            self.assertGreaterEqual(y, -2, f"U+{cp:04X} y={y}")
            self.assertLessEqual(advance, 12, f"U+{cp:04X} adv={advance}")

        with tempfile.TemporaryDirectory() as tmp:
            idx = Path(tmp) / "FusionPixel12.idx"
            generate_unicode_font.write_index(idx, bdf, glyphs)
            data = idx.read_bytes()
            magic, font_size, count = struct.unpack_from("<4sII", data, 0)
            self.assertEqual(magic, b"UFN2")
            self.assertEqual(font_size, bdf.stat().st_size)
            self.assertEqual(count, len(glyphs))
            self.assertEqual(len(data), 12 + count * 16)
            prev = -1
            for i in range(count):
                cp = struct.unpack_from("<I", data, 12 + i * 16)[0]
                self.assertGreater(cp, prev)
                prev = cp

    def test_borrowing_ui_api_guard(self):
        with tempfile.TemporaryDirectory() as tmp:
            bad_cases = [
                'popup_set_header(p, L10N(Title), 0, 0, AlignLeft, AlignTop);',
                'menu_add_item(m, locale_resource_text(res), NULL, 0, NULL, NULL);',
                'text_box_set_text(tb, locale_resource_lookup(0, 1, 0));',
                'dialog_message_set_buttons(d, storage_error_get_text(err), NULL, NULL);',
            ]
            with mock.patch.object(check_locale, "ROOT", Path(tmp)):
                for i, snippet in enumerate(bad_cases):
                    f = Path(tmp) / f"bad_{i}.c"
                    f.write_text(f"void fn(void) {{ {snippet} }}\n", encoding="utf-8")
                    errors = []
                    check_locale.check_source(f, {"Title": "T"}, errors)
                    self.assertTrue(
                        any("non-copying" in e for e in errors),
                        f"Expected non-copying error for {snippet}, got {errors}",
                    )
                good = Path(tmp) / "good.c"
                good.write_text(
                    'void fn(void) { popup_set_header_ref(p, L10N_REF(Title), 0, 0, AlignLeft, AlignTop); }\n',
                    encoding="utf-8",
                )
                errors = []
                check_locale.check_source(good, {"Title": "T"}, errors)
                self.assertEqual(errors, [])


    def test_settings_apps_mapped_in_locale_app_ref(self):
        import json
        import re
        en = json.loads(
            (REPO_ROOT / "applications/services/locale/locales/en-US.json").read_text(encoding="utf-8")
        )["messages"]
        lc = (REPO_ROOT / "applications/services/locale/locale.c").read_text(encoding="utf-8")
        block = lc[lc.index("locale_app_ref") : lc.index("locale_app_text")]
        mapped = {en[k] for k in re.findall(r"L10N_REF\(([A-Za-z0-9_]+)\)", block) if k in en}
        for fam in sorted((REPO_ROOT / "applications/settings").rglob("application.fam")):
            txt = fam.read_text(encoding="utf-8", errors="replace")
            if "FlipperAppType.SETTINGS" not in txt:
                continue
            m = re.search(r'name\s*=\s*"([^"]+)"', txt)
            self.assertIsNotNone(m, f"Missing name in {fam}")
            self.assertIn(m.group(1), mapped, f"Settings app {m.group(1)!r} ({fam}) not mapped in locale_app_ref()")

    def test_no_clipped_negative_frames(self):
        import re
        pat = re.compile(r"canvas_draw_(?:rframe|frame)\(\s*[^,]+,\s*(-?\d+)\s*,\s*(-?\d+)\s*,")
        offenders = []
        for ext in ("*.c", "*.cpp"):
            for path in (REPO_ROOT / "applications").rglob(ext):
                txt = path.read_text(encoding="utf-8", errors="ignore")
                for m in pat.finditer(txt):
                    x, y = int(m.group(1)), int(m.group(2))
                    if x < 0 or y < 0:
                        offenders.append(f"{path.relative_to(REPO_ROOT)}: {m.group(0)}")
        self.assertEqual(offenders, [], f"Clipped negative frame coordinates found: {offenders}")

        archive = (REPO_ROOT / "applications/main/archive/views/archive_browser_view.c").read_text(encoding="utf-8")
        self.assertIn("canvas_draw_rframe(canvas, 0, 0, 51, 15, 1);", archive)
        self.assertIn("canvas_draw_rframe(canvas, 67, 0, 29, 15, 1);", archive)

        locked = (REPO_ROOT / "applications/services/desktop/views/desktop_view_locked.c").read_text(encoding="utf-8")
        self.assertIn("canvas_draw_rframe(canvas, 3, 15 + y, arrow_x + 11, 15, 2);", locked)


if __name__ == "__main__":
    unittest.main()
