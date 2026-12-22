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


    def test_no_text_touching_any_element_pixel_accurate(self):
        import json
        import re
        import struct
        import zlib

        def decode_png_ink(path):
            raw = path.read_bytes()
            if raw[:8] != b"\x89PNG\r\n\x1a\n":
                return None
            pos = 8
            w = h = bd = ct = 0
            plte = trns = None
            idat = bytearray()
            while pos < len(raw):
                ln, typ = struct.unpack(">I4s", raw[pos : pos + 8])
                data = raw[pos + 8 : pos + 8 + ln]
                pos += 12 + ln
                if typ == b"IHDR":
                    w, h, bd, ct, _, _, _ = struct.unpack(">IIBBBBB", data)
                elif typ == b"PLTE":
                    plte = data
                elif typ == b"tRNS":
                    trns = data
                elif typ == b"IDAT":
                    idat.extend(data)
                elif typ == b"IEND":
                    break
            if not w or not h:
                return None
            dec = zlib.decompress(bytes(idat))
            ch = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}[ct]
            bpp = max(1, (ch * bd + 7) // 8)
            stride = (w * ch * bd + 7) // 8
            rows = []
            idx = 0
            prev = bytearray(stride)
            for _ in range(h):
                ft = dec[idx]
                idx += 1
                row = bytearray(dec[idx : idx + stride])
                idx += stride
                if ft == 1:
                    for i in range(bpp, stride):
                        row[i] = (row[i] + row[i - bpp]) & 0xFF
                elif ft == 2:
                    for i in range(stride):
                        row[i] = (row[i] + prev[i]) & 0xFF
                elif ft == 3:
                    for i in range(stride):
                        a = row[i - bpp] if i >= bpp else 0
                        row[i] = (row[i] + ((a + prev[i]) >> 1)) & 0xFF
                elif ft == 4:
                    for i in range(stride):
                        a = row[i - bpp] if i >= bpp else 0
                        b = prev[i]
                        c = prev[i - bpp] if i >= bpp else 0
                        p_val = a + b - c
                        pa, pb, pc = abs(p_val - a), abs(p_val - b), abs(p_val - c)
                        pr = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                        row[i] = (row[i] + pr) & 0xFF
                rows.append(row)
                prev = row
            ink = set()
            for y, row in enumerate(rows):
                for x in range(w):
                    if bd == 1:
                        v = (row[x >> 3] >> (7 - (x & 7))) & 1
                        if ct == 0 and v == 0:
                            ink.add((x, y))
                        elif ct == 3 and plte:
                            r, g, b = plte[v * 3 : v * 3 + 3]
                            a = trns[v] if (trns and v < len(trns)) else 255
                            if a > 128 and r + g + b < 384:
                                ink.add((x, y))
                    elif bd == 2:
                        v = (row[x >> 2] >> (6 - 2 * (x & 3))) & 3
                        if ct == 0 and v < 2:
                            ink.add((x, y))
                        elif ct == 3 and plte:
                            r, g, b = plte[v * 3 : v * 3 + 3]
                            a = trns[v] if (trns and v < len(trns)) else 255
                            if a > 128 and r + g + b < 384:
                                ink.add((x, y))
                    elif bd == 4:
                        v = (row[x >> 1] >> (4 - 4 * (x & 1))) & 15
                        if ct == 0 and v < 8:
                            ink.add((x, y))
                        elif ct == 3 and plte:
                            r, g, b = plte[v * 3 : v * 3 + 3]
                            a = trns[v] if (trns and v < len(trns)) else 255
                            if a > 128 and r + g + b < 384:
                                ink.add((x, y))
                    elif bd == 8:
                        o = x * ch
                        if ct == 0 and row[o] < 128:
                            ink.add((x, y))
                        elif ct == 2 and row[o] + row[o + 1] + row[o + 2] < 384:
                            ink.add((x, y))
                        elif ct == 3 and plte:
                            v = row[o]
                            r, g, b = plte[v * 3 : v * 3 + 3]
                            a = trns[v] if (trns and v < len(trns)) else 255
                            if a > 128 and r + g + b < 384:
                                ink.add((x, y))
                        elif ct == 4 and row[o + 1] > 128 and row[o] < 128:
                            ink.add((x, y))
                        elif ct == 6 and row[o + 3] > 128 and row[o] + row[o + 1] + row[o + 2] < 384:
                            ink.add((x, y))
            return (w, h, ink)

        zh = {}
        for path in sorted(REPO_ROOT.rglob("zh-CN.json")):
            try:
                data = json.loads(path.read_text(encoding="utf-8"))
                msgs = data.get("messages", data) if isinstance(data, dict) else {}
                if isinstance(msgs, dict):
                    for k, v in msgs.items():
                        if isinstance(v, str):
                            zh[k] = v
            except Exception:
                pass

        icon_paths = {
            "I_" + path.stem: path
            for path in sorted((REPO_ROOT / "assets/icons").rglob("*.png"))
        }
        icon_cache = {}

        def get_icon_ink(sym):
            sym = sym.lstrip("&").strip()
            if sym in icon_cache:
                return icon_cache[sym]
            icon_file = icon_paths.get(sym)
            icon_cache[sym] = decode_png_ink(icon_file) if icon_file else None
            return icon_cache[sym]

        bdf_candidates = list(REPO_ROOT.glob("assets/resources/fonts/FusionPixel12.bdf")) or list(
            REPO_ROOT.rglob("FusionPixel12.bdf")
        )
        self.assertTrue(bdf_candidates, "FusionPixel12.bdf not found")
        bdf_path = bdf_candidates[0]
        glyphs = {}
        lines = bdf_path.read_text(encoding="utf-8", errors="ignore").splitlines()
        i = 0
        while i < len(lines):
            if lines[i].startswith("ENCODING "):
                cp = int(lines[i].split()[1])
                dw = 6
                bbx = (0, 0, 0, 0)
                i += 1
                while i < len(lines) and not lines[i].startswith("BITMAP"):
                    if lines[i].startswith("DWIDTH "):
                        dw = int(lines[i].split()[1])
                    elif lines[i].startswith("BBX "):
                        bbx = tuple(int(x) for x in lines[i].split()[1:5])
                    i += 1
                i += 1
                bw, bh, bx, by = bbx
                ink = []
                row = 0
                while i < len(lines) and not lines[i].startswith("ENDCHAR"):
                    hx = lines[i].strip()
                    if hx:
                        val = int(hx, 16)
                        bits = len(hx) * 4
                        for col in range(bw):
                            if val & (1 << (bits - 1 - col)):
                                ink.append((bx + col, -(by + bh - 1 - row)))
                    row += 1
                    i += 1
                glyphs[cp] = (dw, ink)
            i += 1

        def glyph_w(ch):
            g = glyphs.get(ord(ch))
            return g[0] if g else (6 if ord(ch) < 128 else 12)

        def str_w(s):
            return sum(glyph_w(c) for c in s)

        def wrap_lines(text_val, avail):
            out = []
            for raw in text_val.split("\n"):
                cur, w = "", 0
                for ch in raw:
                    cw = glyph_w(ch)
                    if cur and w + cw > avail:
                        out.append(cur)
                        cur, w = ch, cw
                    else:
                        cur += ch
                        w += cw
                out.append(cur)
            return out

        def render_text_ink(x, y, ah, av, text_val, multiline=True, bottom=64):
            if multiline and ah == "AlignLeft" and x == 0:
                x = 2
            if ah == "AlignLeft":
                avail = max(1, 128 - x)
            elif ah == "AlignRight":
                avail = max(1, x)
            else:
                avail = max(1, 2 * min(x, 128 - x))
            ls = wrap_lines(text_val, avail) if multiline else [text_val]
            ascent, descender, line_h = 10, 1, 12
            n = len(ls)
            if av == "AlignTop":
                base0 = y + ascent
            elif av == "AlignCenter":
                base0 = y + (ascent - descender - line_h * (n - 1)) // 2
            else:
                base0 = y - line_h * (n - 1)
            if y >= 0:
                base0 = max(ascent, base0)
            if multiline and base0 + descender <= bottom:
                ls = ls[: 1 + (bottom - base0 - descender) // line_h]
            ink = set()
            for li, line in enumerate(ls):
                lw = str_w(line)
                if ah == "AlignLeft":
                    lx = x
                elif ah == "AlignRight":
                    lx = x - lw
                else:
                    lx = x - lw // 2
                by = base0 + li * line_h
                cx = lx
                for ch in line:
                    g = glyphs.get(ord(ch))
                    if g:
                        dw, gink = g
                        for gx, gy in gink:
                            ink.add((cx + gx, by + gy))
                        cx += dw
                    else:
                        cx += 6 if ord(ch) < 128 else 12
            return ink, ls

        def dilate1(pts):
            return {(x + dx, y + dy) for x, y in pts for dx in (-1, 0, 1) for dy in (-1, 0, 1)}

        def to_ints(expr):
            expr = expr.strip()
            if re.fullmatch(r"-?\d+[uUlL]*", expr):
                return [int(re.sub(r"[uUlL]+$", "", expr))]
            m = re.match(r"^.+\?\s*(-?\d+)[uUlL]*\s*:\s*(-?\d+)[uUlL]*$", expr)
            if m:
                return [int(m.group(1)), int(m.group(2))]
            return []

        def to_aligns(expr):
            expr = expr.strip()
            if expr in ("AlignLeft", "AlignRight", "AlignCenter", "AlignTop", "AlignBottom"):
                return [expr]
            m = re.match(r"^.+\?\s*(Align\w+)\s*:\s*(Align\w+)$", expr)
            if m:
                return [m.group(1), m.group(2)]
            return []

        def strip_comments(code):
            code = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), code, flags=re.S)
            return re.sub(r"//[^\n]*", "", code)

        def parse_calls(code, names):
            pat = re.compile(r"\b(" + "|".join(names) + r")\s*\(")
            out = []
            for m in pat.finditer(code):
                fn, s = m.group(1), m.end()
                d, idx, ins = 1, s, None
                while idx < len(code) and d > 0:
                    c = code[idx]
                    if ins:
                        if c == "\\" and idx + 1 < len(code):
                            idx += 2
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
                    idx += 1
                raw = code[s : idx - 1]
                args, cur, dd, s2, j = [], [], 0, None, 0
                while j < len(raw):
                    c = raw[j]
                    if s2:
                        cur.append(c)
                        if c == "\\" and j + 1 < len(raw):
                            j += 1
                            cur.append(raw[j])
                        elif c == s2:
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

        def resolve_str(expr):
            expr = expr.strip()
            m = re.search(r"L10N(?:_REF)?\s*\(\s*([A-Za-z0-9_]+)\s*\)", expr)
            if m and m.group(1) in zh:
                s = zh[m.group(1)]
                s = re.sub(r"%[-+0# ]*\d*(?:\.\d+)?(?:l|ll|h|z)?[duixX]", "99", s)
                s = re.sub(r"%[-+0# ]*\d*(?:\.\d+)?[fFgG]", "99.9", s)
                s = re.sub(r"%s", "测试", s).replace("%%", "%")
                return s
            m = re.fullmatch(r'"((?:[^"\\]|\\.)*)"', expr)
            return m.group(1).replace("\\n", "\n") if m else None

        def split_functions(code):
            src_lines = code.splitlines()
            chunks, start = [], 0
            for idx, line in enumerate(src_lines):
                if line.startswith("}"):
                    chunks.append((start + 1, "\n".join(src_lines[start : idx + 1])))
                    start = idx + 1
            if start < len(src_lines):
                chunks.append((start + 1, "\n".join(src_lines[start:])))
            return chunks

        def rect_border(x, y, w, h):
            pts = set()
            for px in range(x, x + w):
                pts.add((px, y))
                pts.add((px, y + h - 1))
            for py in range(y, y + h):
                pts.add((x, py))
                pts.add((x + w - 1, py))
            return pts

        def line_pts(x1, y1, x2, y2):
            pts = set()
            if x1 == x2:
                for y in range(min(y1, y2), max(y1, y2) + 1):
                    pts.add((x1, y))
            elif y1 == y2:
                for x in range(min(x1, x2), max(x1, x2) + 1):
                    pts.add((x, y1))
            return pts

        def button_pts(slot, btxt):
            bw = str_w(btxt) + (18 if "center" in slot.lower() else 16)
            if "left" in slot.lower():
                return {(bx, by) for bx in range(0, min(63, bw)) for by in range(51, 64)}
            if "right" in slot.lower():
                return {(bx, by) for bx in range(max(65, 128 - bw), 128) for by in range(51, 64)}
            bx0 = max(0, 64 - bw // 2)
            return {(bx, by) for bx in range(bx0, min(128, bx0 + bw)) for by in range(51, 64)}

        hits = []
        core_scopes = (
            "applications/main",
            "applications/settings",
            "applications/services",
            "applications/system",
        )
        all_scopes = core_scopes + ("applications/external",)

        for scope in all_scopes:
            is_core = scope in core_scopes
            for path in sorted((REPO_ROOT / scope).rglob("*.c")):
                rel = str(path.relative_to(REPO_ROOT))
                if "/tests/" in rel or "/unit_tests/" in rel:
                    continue
                code = strip_comments(path.read_text(encoding="utf-8", errors="ignore"))
                has_dialog = "dialog_ex_set_" in code
                has_popup = "popup_set_" in code
                has_widget = is_core and "widget_add_" in code
                has_canvas = (
                    is_core
                    and rel not in ("applications/services/gui/elements.c", "applications/services/gui/canvas.c")
                    and ("canvas_draw_str" in code or "elements_multiline_text" in code)
                )
                if not (has_dialog or has_popup or has_widget or has_canvas):
                    continue

                for base_ln, chunk in split_functions(code):
                    chunk_lines = chunk.splitlines()

                    def same_branch(l1, l2):
                        lo, hi = min(l1, l2) - base_ln, max(l1, l2) - base_ln
                        mid = "\n".join(chunk_lines[lo:hi])
                        return (
                            "else" not in mid
                            and "case " not in mid
                            and "return" not in mid
                            and "break;" not in mid
                            and "furi_thread_flags_wait" not in mid
                            and "furi_delay" not in mid
                        )

                    for kind, prefix in (("DialogEx", "dialog_ex_set_"), ("Popup", "popup_set_")):
                        if prefix not in chunk:
                            continue
                        calls = parse_calls(
                            chunk,
                            [
                                prefix + "header",
                                prefix + "header_ref",
                                prefix + "text",
                                prefix + "text_ref",
                                prefix + "icon",
                                prefix + "reset",
                                "dialog_ex_set_left_button_text",
                                "dialog_ex_set_left_button_text_ref",
                                "dialog_ex_set_center_button_text",
                                "dialog_ex_set_center_button_text_ref",
                                "dialog_ex_set_right_button_text",
                                "dialog_ex_set_right_button_text_ref",
                            ],
                        )
                        states = []
                        cur = {}
                        prev_ln = None
                        for ln, fn, args in calls:
                            al = base_ln + ln - 1
                            if prev_ln is not None and not same_branch(prev_ln, al):
                                if cur:
                                    states.append(dict(cur))
                                cur = {}
                            prev_ln = al
                            if fn.endswith("_reset"):
                                if cur:
                                    states.append(dict(cur))
                                cur = {}
                                continue
                            slot = None
                            if "_header" in fn:
                                slot = "header"
                            elif "_text" in fn and "button" not in fn:
                                slot = "text"
                            elif fn.endswith("_icon"):
                                slot = "icon"
                            elif "left_button" in fn:
                                slot = "lbtn"
                            elif "center_button" in fn:
                                slot = "cbtn"
                            elif "right_button" in fn:
                                slot = "rbtn"
                            if slot in cur:
                                states.append(dict(cur))
                            if slot in ("header", "text") and len(args) >= 6:
                                if args[1].strip() == "NULL":
                                    cur.pop(slot, None)
                                else:
                                    xs, ys = to_ints(args[2]), to_ints(args[3])
                                    ahs, avs = to_aligns(args[4]), to_aligns(args[5])
                                    txt = resolve_str(args[1])
                                    if xs and ys and ahs and avs and txt:
                                        n_br = max(len(xs), len(ys), len(ahs), len(avs))
                                        variants = []
                                        for bi in range(n_br):
                                            vx = xs[min(bi, len(xs) - 1)]
                                            vy = ys[min(bi, len(ys) - 1)]
                                            vah = ahs[min(bi, len(ahs) - 1)]
                                            vav = avs[min(bi, len(avs) - 1)]
                                            ink, ls = render_text_ink(vx, vy, vah, vav, txt, True, bottom=64)
                                            variants.append((al, ink, txt, ls, (vx, vy, vah, vav)))
                                        cur[slot] = variants
                            elif slot == "icon" and len(args) >= 4:
                                if args[3].strip() == "NULL":
                                    cur.pop("icon", None)
                                else:
                                    xs, ys = to_ints(args[1]), to_ints(args[2])
                                    ic = get_icon_ink(args[3])
                                    if xs and ys and ic:
                                        cur["icon"] = (
                                            al,
                                            args[3],
                                            {(xs[0] + ix, ys[0] + iy) for ix, iy in ic[2]},
                                        )
                            elif slot in ("lbtn", "cbtn", "rbtn") and len(args) >= 2:
                                if args[1].strip() == "NULL":
                                    cur.pop(slot, None)
                                else:
                                    btxt = resolve_str(args[1]) or "XXXX"
                                    cur[slot] = (al, slot, button_pts(slot, btxt))
                        if cur:
                            states.append(dict(cur))
                        seen = set()
                        for st in states:
                            hdrs = st.get("header", [])
                            txts = st.get("text", [])
                            ic = st.get("icon")
                            btns = [st[k] for k in ("lbtn", "cbtn", "rbtn") if k in st]
                            if ic:
                                for h in [hdrs[-1]] if hdrs else []:
                                    if dilate1(h[1]) & ic[2]:
                                        msg = f"{kind} hdr-icon {rel}:{h[0]} {h[2]!r}@{h[4]} vs {ic[1]} ov={len(h[1] & ic[2])} touch={len(dilate1(h[1]) & ic[2])}"
                                        if msg not in seen:
                                            seen.add(msg)
                                            hits.append(msg)
                                for t in [txts[-1]] if txts else []:
                                    if dilate1(t[1]) & ic[2]:
                                        msg = f"{kind} body-icon {rel}:{t[0]} {t[2]!r}@{t[4]} vs {ic[1]} ov={len(t[1] & ic[2])} touch={len(dilate1(t[1]) & ic[2])}"
                                        if msg not in seen:
                                            seen.add(msg)
                                            hits.append(msg)
                            if hdrs and txts:
                                h, t = hdrs[-1], txts[-1]
                                if dilate1(h[1]) & t[1]:
                                    msg = f"{kind} hdr-body {rel}:{h[0]}&{t[0]} {h[2]!r} vs {t[2]!r} touch={len(dilate1(h[1]) & t[1])}"
                                    if msg not in seen:
                                        seen.add(msg)
                                        hits.append(msg)
                            for b in btns:
                                for t in txts:
                                    if dilate1(t[1]) & b[2]:
                                        msg = f"{kind} body-btn {rel}:{t[0]} {t[2]!r} lines={t[3]} vs {b[1]} touch={len(dilate1(t[1]) & b[2])}"
                                        if msg not in seen:
                                            seen.add(msg)
                                            hits.append(msg)

                    if has_widget and "widget_add_" in chunk:
                        calls = parse_calls(
                            chunk,
                            [
                                "widget_add_string_element",
                                "widget_add_string_element_ref",
                                "widget_add_string_multiline_element",
                                "widget_add_string_multiline_element_ref",
                                "widget_add_icon_element",
                                "widget_add_frame_element",
                                "widget_add_button_element",
                                "widget_add_button_element_ref",
                            ],
                        )
                        texts, icons, frames, btns = [], [], [], []
                        for ln, fn, args in calls:
                            al = base_ln + ln - 1
                            if fn.startswith("widget_add_string") and len(args) >= 7:
                                xs, ys = to_ints(args[1]), to_ints(args[2])
                                txt = resolve_str(args[6])
                                if xs and ys and txt and args[5] in ("FontPrimary", "FontSecondary"):
                                    ink, ls = render_text_ink(
                                        xs[0], ys[0], args[3], args[4], txt, "multiline" in fn, bottom=64
                                    )
                                    texts.append((al, ink, txt, ls))
                            elif fn == "widget_add_icon_element" and len(args) >= 4:
                                xs, ys = to_ints(args[1]), to_ints(args[2])
                                ic = get_icon_ink(args[3])
                                if xs and ys and ic:
                                    icons.append(
                                        (al, args[3], {(xs[0] + ix, ys[0] + iy) for ix, iy in ic[2]})
                                    )
                            elif fn == "widget_add_frame_element" and len(args) >= 5:
                                fxs, fys, fws, fhs = (
                                    to_ints(args[1]),
                                    to_ints(args[2]),
                                    to_ints(args[3]),
                                    to_ints(args[4]),
                                )
                                if fxs and fys and fws and fhs:
                                    frames.append(
                                        (
                                            al,
                                            f"frame({fxs[0]},{fys[0]},{fws[0]},{fhs[0]})",
                                            rect_border(fxs[0], fys[0], fws[0], fhs[0]),
                                        )
                                    )
                            elif "button" in fn and len(args) >= 3:
                                btype = args[1].strip()
                                btxt = resolve_str(args[2]) or "XXXX"
                                btns.append((al, btype, button_pts(btype, btxt)))
                        for t in texts:
                            d1 = dilate1(t[1])
                            for ic in icons:
                                if same_branch(t[0], ic[0]) and (d1 & ic[2]):
                                    hits.append(
                                        f"Widget txt-icon {rel}:{t[0]} {t[2]!r} vs {ic[1]} ov={len(t[1] & ic[2])} touch={len(d1 & ic[2])}"
                                    )
                            for fr in frames:
                                if same_branch(t[0], fr[0]) and (d1 & fr[2]):
                                    hits.append(
                                        f"Widget txt-frame {rel}:{t[0]} {t[2]!r} vs {fr[1]} ov={len(t[1] & fr[2])} touch={len(d1 & fr[2])}"
                                    )
                            for b in btns:
                                if same_branch(t[0], b[0]) and (d1 & b[2]):
                                    hits.append(
                                        f"Widget txt-btn {rel}:{t[0]} {t[2]!r} lines={t[3]} vs {b[1]} touch={len(d1 & b[2])}"
                                    )
                        for idx_a in range(len(texts)):
                            for idx_b in range(idx_a + 1, len(texts)):
                                if same_branch(texts[idx_a][0], texts[idx_b][0]) and (
                                    dilate1(texts[idx_a][1]) & texts[idx_b][1]
                                ):
                                    hits.append(
                                        f"Widget txt-txt {rel}:{texts[idx_a][0]}&{texts[idx_b][0]} {texts[idx_a][2]!r} vs {texts[idx_b][2]!r} touch={len(dilate1(texts[idx_a][1]) & texts[idx_b][1])}"
                                    )

                    if has_canvas and ("canvas_draw_str" in chunk or "elements_multiline_text" in chunk):
                        buf_map = {}
                        for _, fn, args in parse_calls(
                            chunk, ["snprintf", "furi_string_printf", "furi_string_set"]
                        ):
                            if len(args) >= 3:
                                fmt = resolve_str(args[2] if fn == "snprintf" else args[1])
                                if fmt:
                                    buf_map[args[0].strip()] = fmt
                        calls = parse_calls(
                            chunk,
                            [
                                "canvas_set_font",
                                "canvas_set_color",
                                "canvas_draw_str",
                                "canvas_draw_str_aligned",
                                "elements_multiline_text",
                                "elements_multiline_text_aligned",
                                "canvas_draw_icon",
                                "canvas_draw_frame",
                                "canvas_draw_rframe",
                                "canvas_draw_line",
                                "elements_bubble",
                                "elements_frame",
                                "elements_button_left",
                                "elements_button_center",
                                "elements_button_right",
                            ],
                        )
                        texts, others = [], []
                        cur_font, cur_color = "FontSecondary", "ColorBlack"
                        for ln, fn, args in calls:
                            al = base_ln + ln - 1
                            if fn == "canvas_set_font" and len(args) >= 2:
                                cur_font = args[1]
                            elif fn == "canvas_set_color" and len(args) >= 2:
                                cur_color = args[1]
                            elif cur_color == "ColorBlack" and cur_font in ("FontPrimary", "FontSecondary"):
                                if fn == "canvas_draw_str" and len(args) >= 4:
                                    xs, ys = to_ints(args[1]), to_ints(args[2])
                                    txt = resolve_str(args[3]) or buf_map.get(args[3].strip())
                                    if xs and ys and txt:
                                        ink, _ = render_text_ink(xs[0], ys[0], "AlignLeft", "AlignBottom", txt, False)
                                        texts.append((al, fn, ink, txt))
                                elif fn in ("canvas_draw_str_aligned", "elements_multiline_text_aligned") and len(args) >= 6:
                                    xs, ys = to_ints(args[1]), to_ints(args[2])
                                    ahs, avs = to_aligns(args[3]), to_aligns(args[4])
                                    txt = resolve_str(args[5]) or buf_map.get(args[5].strip())
                                    if xs and ys and ahs and avs and txt:
                                        ink, _ = render_text_ink(
                                            xs[0], ys[0], ahs[0], avs[0], txt, "multiline" in fn
                                        )
                                        texts.append((al, fn, ink, txt))
                                elif fn == "elements_multiline_text" and len(args) >= 4:
                                    xs, ys = to_ints(args[1]), to_ints(args[2])
                                    txt = resolve_str(args[3]) or buf_map.get(args[3].strip())
                                    if xs and ys and txt:
                                        ink, _ = render_text_ink(xs[0], ys[0], "AlignLeft", "AlignBottom", txt, True)
                                        texts.append((al, fn, ink, txt))
                            if cur_color == "ColorBlack":
                                if fn == "canvas_draw_icon" and len(args) >= 4:
                                    xs, ys = to_ints(args[1]), to_ints(args[2])
                                    ic = get_icon_ink(args[3])
                                    if xs and ys and ic and not (ic[0] >= 120 and ic[1] >= 50):
                                        others.append(
                                            (al, args[3], {(xs[0] + ix, ys[0] + iy) for ix, iy in ic[2]})
                                        )
                                elif fn in ("canvas_draw_frame", "canvas_draw_rframe", "elements_frame") and len(args) >= 5:
                                    xs, ys, ws, hs = (
                                        to_ints(args[1]),
                                        to_ints(args[2]),
                                        to_ints(args[3]),
                                        to_ints(args[4]),
                                    )
                                    if xs and ys and ws and hs:
                                        others.append(
                                            (
                                                al,
                                                f"{fn}({xs[0]},{ys[0]},{ws[0]},{hs[0]})",
                                                rect_border(xs[0], ys[0], ws[0], hs[0]),
                                            )
                                        )
                                elif fn == "elements_bubble" and len(args) >= 5:
                                    xs, ys, ws, hs = (
                                        to_ints(args[1]),
                                        to_ints(args[2]),
                                        to_ints(args[3]),
                                        to_ints(args[4]),
                                    )
                                    if xs and ys and ws and hs:
                                        others.append(
                                            (
                                                al,
                                                f"bubble({xs[0]},{ys[0]},{ws[0]},{hs[0]})",
                                                rect_border(xs[0] + 4, ys[0], ws[0], hs[0]),
                                            )
                                        )
                                elif fn == "canvas_draw_line" and len(args) >= 5:
                                    x1, y1, x2, y2 = (
                                        to_ints(args[1]),
                                        to_ints(args[2]),
                                        to_ints(args[3]),
                                        to_ints(args[4]),
                                    )
                                    if x1 and y1 and x2 and y2:
                                        pts = line_pts(x1[0], y1[0], x2[0], y2[0])
                                        if pts:
                                            others.append(
                                                (al, f"line({x1[0]},{y1[0]},{x2[0]},{y2[0]})", pts)
                                            )
                                elif fn in ("elements_button_left", "elements_button_center", "elements_button_right") and len(args) >= 2:
                                    btxt = resolve_str(args[1]) or "XXXX"
                                    others.append((al, fn, button_pts(fn, btxt)))
                        for t in texts:
                            d1 = dilate1(t[2])
                            for o in others:
                                if same_branch(t[0], o[0]) and (d1 & o[2]):
                                    hits.append(
                                        f"Canvas {rel}:{t[0]} {t[3]!r} vs {o[1]} ov={len(t[2] & o[2])} touch={len(d1 & o[2])}"
                                    )
                        for idx_a in range(len(texts)):
                            for idx_b in range(idx_a + 1, len(texts)):
                                if same_branch(texts[idx_a][0], texts[idx_b][0]) and (
                                    dilate1(texts[idx_a][2]) & texts[idx_b][2]
                                ):
                                    hits.append(
                                        f"Canvas txt-txt {rel}:{texts[idx_a][0]}&{texts[idx_b][0]} {texts[idx_a][3]!r} vs {texts[idx_b][3]!r} touch={len(dilate1(texts[idx_a][2]) & texts[idx_b][2])}"
                                    )

        self.assertEqual(
            hits,
            [],
            f"Pixel-level text-to-element touch/overlap violations ({len(hits)}):\n"
            + "\n".join(hits),
        )


if __name__ == "__main__":
    unittest.main()
