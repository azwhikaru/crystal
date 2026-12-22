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

    def test_no_clipped_text_coordinates(self):
        import re

        def strip_comments(code):
            code = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), code, flags=re.S)
            return re.sub(r"//[^\n]*", "", code)

        def parse_calls(code, func_names):
            pat = re.compile(r"\b(" + "|".join(func_names) + r")\s*\(")
            results = []
            for m in pat.finditer(code):
                fname = m.group(1)
                start = m.end()
                depth, i, in_str = 1, start, None
                while i < len(code) and depth > 0:
                    ch = code[i]
                    if in_str:
                        if ch == "\\" and i + 1 < len(code):
                            i += 2
                            continue
                        if ch == in_str:
                            in_str = None
                    else:
                        if ch in ('"', "'"):
                            in_str = ch
                        elif ch == "(":
                            depth += 1
                        elif ch == ")":
                            depth -= 1
                    i += 1
                args_str = code[start : i - 1]
                args, cur, d, ins, j = [], [], 0, None, 0
                while j < len(args_str):
                    c = args_str[j]
                    if ins:
                        cur.append(c)
                        if c == "\\" and j + 1 < len(args_str):
                            cur.append(args_str[j + 1])
                            j += 2
                            continue
                        if c == ins:
                            ins = None
                    else:
                        if c in ('"', "'"):
                            ins = c
                            cur.append(c)
                        elif c in "([{":
                            d += 1
                            cur.append(c)
                        elif c in ")]}":
                            d -= 1
                            cur.append(c)
                        elif c == "," and d == 0:
                            args.append("".join(cur).strip())
                            cur = []
                        else:
                            cur.append(c)
                    j += 1
                if cur:
                    args.append("".join(cur).strip())
                results.append((code.count("\n", 0, m.start()) + 1, fname, args))
            return results

        def to_int(s):
            s = s.strip()
            return int(re.sub(r"[uUlL]+$", "", s)) if re.fullmatch(r"-?\d+[uUlL]*", s) else None

        funcs = [
            "canvas_set_font",
            "canvas_set_custom_u8g2_font",
            "canvas_draw_str",
            "canvas_draw_str_aligned",
            "elements_draw_fitted_text",
            "widget_add_string_element",
            "widget_add_string_element_ref",
            "widget_add_text_box_element",
            "widget_add_text_box_element_ref",
            "widget_add_text_scroll_element",
            "widget_add_text_scroll_element_ref",
        ]
        is_12px = lambda f: f in ("FontPrimary", "FontSecondary", "FontCompact")
        # External file using a tiny 4x6 custom font throughout its draw helper.
        custom_font_allowlist = {"applications/external/flizzer_tracker/view/pattern_editor.c"}
        core_scopes = (
            "applications/main",
            "applications/settings",
            "applications/services",
            "applications/system",
        )
        offenders = []
        for scope in (*core_scopes, "applications/external"):
            is_core = scope != "applications/external"
            for path in sorted((REPO_ROOT / scope).rglob("*.c")):
                rel = str(path.relative_to(REPO_ROOT))
                if "/tests/" in rel or "/unit_tests/" in rel or rel in custom_font_allowlist:
                    continue
                code = strip_comments(path.read_text(encoding="utf-8", errors="ignore"))
                portrait = "Vertical" in code
                cur_font = "FontSecondary"
                for ln, fn, args in parse_calls(code, funcs):
                    if fn == "canvas_set_font" and len(args) >= 2:
                        cur_font = args[1]
                    elif fn == "canvas_set_custom_u8g2_font":
                        cur_font = "Custom"
                    elif fn == "canvas_draw_str" and len(args) >= 4 and is_12px(cur_font):
                        y = to_int(args[2])
                        if y is not None and 0 <= y < 10:
                            offenders.append(f"top_clip {rel}:{ln} y={y}")
                        elif y is not None and y >= 63 and not portrait:
                            offenders.append(f"bot_clip {rel}:{ln} y={y}")
                    elif fn == "canvas_draw_str_aligned" and len(args) >= 6 and is_12px(cur_font):
                        y, av = to_int(args[2]), args[4]
                        if y is not None:
                            if av == "AlignBottom" and 0 <= y < 10:
                                offenders.append(f"top_clip {rel}:{ln} bot_y={y}")
                            elif av == "AlignBottom" and y >= 63 and not portrait:
                                offenders.append(f"bot_clip {rel}:{ln} bot_y={y}")
                            elif av == "AlignTop" and y > 52 and not portrait:
                                offenders.append(f"bot_clip {rel}:{ln} top_y={y}")
                    elif fn == "elements_draw_fitted_text" and len(args) >= 7 and is_12px(cur_font):
                        y, av = to_int(args[2]), args[4]
                        if y is not None:
                            if av == "AlignBottom" and 0 <= y < 10:
                                offenders.append(f"top_clip {rel}:{ln} fitted_bot_y={y}")
                            elif av == "AlignTop" and y > 52 and not portrait:
                                offenders.append(f"bot_clip {rel}:{ln} fitted_top_y={y}")
                    elif fn in ("widget_add_string_element", "widget_add_string_element_ref") and len(args) >= 7:
                        y, av, fnt = to_int(args[2]), args[4], args[5]
                        if is_12px(fnt) and y is not None:
                            if av == "AlignBottom" and 0 <= y < 10:
                                offenders.append(f"top_clip {rel}:{ln} widget_bot_y={y}")
                            elif av == "AlignTop" and y > 52 and not portrait:
                                offenders.append(f"bot_clip {rel}:{ln} widget_top_y={y}")
                    elif is_core and fn in (
                        "widget_add_text_box_element",
                        "widget_add_text_box_element_ref",
                        "widget_add_text_scroll_element",
                        "widget_add_text_scroll_element_ref",
                    ) and len(args) >= 5:
                        x, y, w, h = to_int(args[1]), to_int(args[2]), to_int(args[3]), to_int(args[4])
                        if x is not None and w is not None and x + w > 128:
                            offenders.append(f"box_overflow {rel}:{ln} x={x}+w={w}")
                        if y is not None and h is not None and y + h > 64:
                            offenders.append(f"box_overflow {rel}:{ln} y={y}+h={h}")
        self.assertEqual(offenders, [], f"Clipped text/box coordinates found:\n" + "\n".join(offenders))

        # Verify systemic runtime guards in elements.c and widget.c
        elements_c = (REPO_ROOT / "applications/services/gui/elements.c").read_text(encoding="utf-8")
        self.assertIn("y = CLAMP(y, max_y, ascent);", elements_c)
        self.assertIn("if(x + (int32_t)width > canvas_w) width = (size_t)(canvas_w - x);", elements_c)
        widget_c = (REPO_ROOT / "applications/services/gui/modules/widget.c").read_text(encoding="utf-8")
        self.assertIn("widget_element_string_multiline_draw_bounded", widget_c)
        self.assertIn("widget_element_text_box_draw_bounded", widget_c)
        self.assertIn("widget_element_text_scroll_draw_bounded", widget_c)

    def test_no_text_touching_dividers_or_edges(self):
        import re

        def strip_comments(code):
            code = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), code, flags=re.S)
            return re.sub(r"//[^\n]*", "", code)

        def to_int(s):
            s = s.strip()
            return int(re.sub(r"[uUlL]+$", "", s)) if re.fullmatch(r"-?\d+[uUlL]*", s) else None

        # Exact FusionPixel12 extents across all 37,935 glyphs:
        # top = baseline - 9, bot = baseline + 1 (0 glyphs reach +2).
        def text_rows(y, av):
            if av == "AlignTop":
                return y + 1, y + 11
            return y - 9, y + 1

        def parse_calls(code, func_names):
            pat = re.compile(r"\b(" + "|".join(func_names) + r")\s*\(")
            out = []
            for m in pat.finditer(code):
                fn, s = m.group(1), m.end()
                d, i, ins = 1, s, None
                while i < len(code) and d > 0:
                    c = code[i]
                    if ins:
                        if c == "\\" and i + 1 < len(code):
                            i += 2
                            continue
                        if c == ins:
                            ins = None
                    else:
                        if c in ('"', "'"):
                            ins = c
                        elif c == "(":
                            d += 1
                        elif c == ")":
                            d -= 1
                    i += 1
                astr = code[s : i - 1]
                args, cur, dd, s2, j = [], [], 0, None, 0
                while j < len(astr):
                    c = astr[j]
                    if s2:
                        cur.append(c)
                        if c == "\\" and j + 1 < len(astr):
                            cur.append(astr[j + 1])
                            j += 2
                            continue
                        if c == s2:
                            s2 = None
                    else:
                        if c in ('"', "'"):
                            s2 = c
                            cur.append(c)
                        elif c in "([{":
                            dd += 1
                            cur.append(c)
                        elif c in ")]}":
                            dd -= 1
                            cur.append(c)
                        elif c == "," and dd == 0:
                            args.append("".join(cur).strip())
                            cur = []
                        else:
                            cur.append(c)
                    j += 1
                if cur:
                    args.append("".join(cur).strip())
                out.append((code.count("\n", 0, m.start()) + 1, fn, args))
            return out

        skip_hlines = {
            "applications/main/archive/views/archive_browser_view.c",
            "applications/services/gui/elements.c",
            "applications/services/gui/canvas.c",
        }
        funcs = [
            "canvas_draw_line",
            "canvas_draw_str",
            "canvas_draw_str_aligned",
            "elements_draw_fitted_text",
        ]
        offenders = []
        for scope in (
            "applications/main",
            "applications/settings",
            "applications/services",
            "applications/system",
        ):
            for path in sorted((REPO_ROOT / scope).rglob("*.c")):
                rel = str(path.relative_to(REPO_ROOT))
                if "/tests/" in rel or "/unit_tests/" in rel:
                    continue
                code = strip_comments(path.read_text(encoding="utf-8", errors="ignore"))
                for m in re.finditer(
                    r"canvas_draw_str_aligned\([^,]+,\s*12[78]\s*,[^,]+,\s*AlignRight", code
                ):
                    ln = code.count("\n", 0, m.start()) + 1
                    offenders.append(f"right_edge {rel}:{ln}")
                if rel in skip_hlines:
                    continue
                calls = parse_calls(code, funcs)
                hlines = []
                texts = []
                for ln, fn, args in calls:
                    if fn == "canvas_draw_line" and len(args) >= 5:
                        x1, y1, x2, y2 = (
                            to_int(args[1]),
                            to_int(args[2]),
                            to_int(args[3]),
                            to_int(args[4]),
                        )
                        if y1 is not None and y1 == y2 and x1 is not None and x2 is not None:
                            hlines.append((ln, y1, min(x1, x2), max(x1, x2)))
                    elif fn == "canvas_draw_str" and len(args) >= 3:
                        y = to_int(args[2])
                        if y is not None:
                            texts.append((ln, fn, to_int(args[1]), y, "Base"))
                    elif fn in ("canvas_draw_str_aligned", "elements_draw_fitted_text") and len(args) >= 5:
                        y, av = to_int(args[2]), args[4]
                        if y is not None and av in ("AlignTop", "AlignBottom"):
                            texts.append((ln, fn, to_int(args[1]), y, av))
                for hln, hy, hx0, hx1 in hlines:
                    for tln, tfn, tx, ty, tav in texts:
                        if abs(tln - hln) > 45:
                            continue
                        lo, hi = min(tln, hln), max(tln, hln)
                        between = "\n".join(code.splitlines()[lo:hi])
                        if "case " in between:
                            continue
                        if tx is not None and (tx > hx1 + 1):
                            continue
                        top, bot = text_rows(ty, tav)
                        if top - 1 <= hy <= bot + 1:
                            offenders.append(
                                f"line_touch {rel}: line@{hln}(y={hy},x={hx0}..{hx1}) vs {tfn}@{tln}(y={ty},{tav},rows={top}..{bot})"
                            )

        self.assertEqual(offenders, [], "Text touching dividers or edges:\n" + "\n".join(offenders))

        # Verify systemic inset guards in elements.c and widget_element_text_scroll.c
        elements_c = (REPO_ROOT / "applications/services/gui/elements.c").read_text(encoding="utf-8")
        self.assertIn("if(horizontal == AlignLeft && x == 0 && canvas_width(canvas) >= 16) x = 2;", elements_c)
        self.assertIn("if(horizontal == AlignLeft && x == 0 && width > 3) {", elements_c)
        self.assertIn("((int32_t)canvas_height(canvas) - descender - 1)", elements_c)
        scroll_c = (
            REPO_ROOT / "applications/services/gui/modules/widget_elements/widget_element_text_scroll.c"
        ).read_text(encoding="utf-8")
        self.assertIn("const uint8_t draw_x = (model->x == 0) ? 2 : model->x;", scroll_c)


if __name__ == "__main__":
    unittest.main()
