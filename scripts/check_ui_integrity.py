#!/usr/bin/env python3
"""Global pre-build UI, font, clipping, localization, and pixel zero-touch integrity gate.

Checks ALL core scopes (applications/{main,settings,services,system}) AND ALL external
applications (applications/external, both .c and .cpp) across 4 defect classes:
  1. Localization completeness (via scripts/check_locale.py with ':' & wrapper fixes)
  2. Non-Unicode / small / custom u8g2 fonts drawing CJK / non-ASCII text
  3. Screen/box clipping & elements_text_box overlapping bottom buttons
  4. Pixel-level PNG + BDF strict >= 1 px zero-touch across DialogEx, Popup, Widget, Canvas

Exits non-zero on any violation. Pass --stamp <path> to write a stamp file on success.
"""

import argparse
from collections import ChainMap
import json
import re
import struct
import sys
import zlib
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

import check_locale as cl

ROOT = SCRIPT_DIR.parent
CORE_SCOPES = (
    "applications/main",
    "applications/settings",
    "applications/services",
    "applications/system",
)
ALL_SCOPES = CORE_SCOPES + ("applications/external",)
UNICODE_FONTS = {"FontPrimary", "FontSecondary", "FontCompact"}
NON_UNICODE_FONTS = {"FontBatteryPercent", "FontKeyboard", "FontBigNumbers"}


def iter_sources(root=ROOT):
    for scope in ALL_SCOPES:
        base = root / scope
        if not base.exists():
            continue
        for ext in ("*.c", "*.cpp"):
            for path in sorted(base.rglob(ext)):
                rel = path.relative_to(root).as_posix()
                if "/tests/" in rel or "/unit_tests/" in rel:
                    continue
                yield path, rel


def strip_comments(code):
    code = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), code, flags=re.S)
    return re.sub(r"//[^\n]*", "", code)


def parse_calls(code, names):
    pat = re.compile(r"\b(" + "|".join(re.escape(n) for n in names) + r")\s*\(")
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


def to_int(expr):
    expr = expr.strip()
    return int(re.sub(r"[uUlL]+$", "", expr)) if re.fullmatch(r"-?\d+[uUlL]*", expr) else None


def to_ints(expr):
    expr = expr.strip()
    if re.fullmatch(r"-?\d+[uUlL]*", expr):
        return [int(re.sub(r"[uUlL]+$", "", expr))]
    am = re.fullmatch(r"(-?\d+)\s*([+-])\s*(\d+)", expr)
    if am:
        a, op, b = int(am.group(1)), am.group(2), int(am.group(3))
        return [a + b if op == "+" else a - b]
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


def load_zh_maps(root=ROOT):
    zh_global = {}
    zh_by_app = {}
    for path in sorted(root.rglob("zh-CN.json")):
        try:
            data = json.loads(path.read_text(encoding="utf-8"))
            msgs = data.get("messages", data) if isinstance(data, dict) else {}
            if not isinstance(msgs, dict):
                continue
            rel = path.relative_to(root).as_posix()
            app_root = str(Path(rel).parent.parent.as_posix())
            app_map = zh_by_app.setdefault(app_root, {})
            for k, v in msgs.items():
                if isinstance(v, str):
                    app_map[k] = v
                    zh_global.setdefault(k, v)
        except Exception:
            pass
    return zh_global, zh_by_app


def zh_for_file(rel, zh_global, zh_by_app):
    for app_root, amap in zh_by_app.items():
        if rel.startswith(app_root + "/"):
            return ChainMap(amap, zh_global)
    return zh_global


def decode_png_ink(path):
    try:
        raw = path.read_bytes()
        if raw[:8] != b"\x89PNG\r\n\x1a\n":
            return None
        pos = 8
        w = h = bd = ct = inter = 0
        plte = trns = None
        idat = bytearray()
        while pos < len(raw):
            ln, typ = struct.unpack(">I4s", raw[pos : pos + 8])
            data = raw[pos + 8 : pos + 8 + ln]
            pos += 12 + ln
            if typ == b"IHDR":
                w, h, bd, ct, _, _, inter = struct.unpack(">IIBBBBB", data)
            elif typ == b"PLTE":
                plte = data
            elif typ == b"tRNS":
                trns = data
            elif typ == b"IDAT":
                idat.extend(data)
            elif typ == b"IEND":
                break
        if not w or not h or inter != 0 or ct not in (0, 2, 3, 4, 6):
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
                    elif ct == 3 and plte and v * 3 + 3 <= len(plte):
                        r, g, b = plte[v * 3 : v * 3 + 3]
                        a = trns[v] if (trns and v < len(trns)) else 255
                        if a > 128 and r + g + b < 384:
                            ink.add((x, y))
                elif bd == 2:
                    v = (row[x >> 2] >> (6 - 2 * (x & 3))) & 3
                    if ct == 0 and v < 2:
                        ink.add((x, y))
                    elif ct == 3 and plte and v * 3 + 3 <= len(plte):
                        r, g, b = plte[v * 3 : v * 3 + 3]
                        a = trns[v] if (trns and v < len(trns)) else 255
                        if a > 128 and r + g + b < 384:
                            ink.add((x, y))
                elif bd == 4:
                    v = (row[x >> 1] >> (4 - 4 * (x & 1))) & 15
                    if ct == 0 and v < 8:
                        ink.add((x, y))
                    elif ct == 3 and plte and v * 3 + 3 <= len(plte):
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
                    elif ct == 3 and plte and row[o] * 3 + 3 <= len(plte):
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
    except Exception:
        return None


def load_bdf_glyphs(root=ROOT):
    bdf_candidates = list(root.glob("assets/fonts/FusionPixel12.bdf")) or list(
        root.glob("assets/resources/fonts/FusionPixel12.bdf")
    )
    if not bdf_candidates:
        raise FileNotFoundError("FusionPixel12.bdf not found")
    glyphs = {}
    lines = bdf_candidates[0].read_text(encoding="utf-8", errors="ignore").splitlines()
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
    return glyphs


def has_non_ascii(s):
    return any(ord(c) > 127 for c in s)


def check_non_unicode_fonts(sources, zh_global, zh_by_app, errors):
    """Detect any non-ASCII/CJK localized text rendered inside a non-Unicode font scope."""
    buf_calls_re = re.compile(
        r"\b(snprintf|furi_string_printf|furi_string_set_str|furi_string_alloc_printf)\s*\("
    )
    l10n_re = re.compile(r"\b(?:L10N_REF|L10N|locale_get)\s*\(\s*(?:[A-Za-z_]\w*\s*,\s*)?([A-Za-z0-9_]+)\s*\)")
    draw_fns = (
        "canvas_draw_str",
        "canvas_draw_str_aligned",
        "elements_multiline_text",
        "elements_multiline_text_aligned",
        "elements_multiline_text_bounded",
        "elements_draw_fitted_text",
        "elements_text_box",
        "elements_button_left",
        "elements_button_center",
        "elements_button_right",
        "elements_button_bounded",
        "elements_scrollable_text_line",
        "elements_scrollable_text_line_centered",
    )
    for path, rel in sources:
        txt = path.read_text(encoding="utf-8", errors="ignore")
        if not any(
            tok in txt
            for tok in ("FontBatteryPercent", "FontKeyboard", "FontBigNumbers", "canvas_set_custom_u8g2_font")
        ):
            continue
        zh = zh_for_file(rel, zh_global, zh_by_app)
        clean = strip_comments(txt)
        for base_ln, chunk in split_functions(clean):
            if not any(
                tok in chunk
                for tok in ("FontBatteryPercent", "FontKeyboard", "FontBigNumbers", "canvas_set_custom_u8g2_font")
            ):
                continue
            lines = chunk.splitlines()
            stack = ["Unicode"]
            cjk_bufs = {}
            for idx, line in enumerate(lines):
                al = base_ln + idx
                if "canvas_set_font" in line:
                    if any(u in line for u in UNICODE_FONTS):
                        stack[-1] = "Unicode"
                    else:
                        for nf in NON_UNICODE_FONTS:
                            if nf in line:
                                stack[-1] = nf
                                break
                elif "canvas_set_custom_u8g2_font" in line:
                    stack[-1] = "CustomU8g2"
                cur_font = stack[-1]

                bm = buf_calls_re.search(line)
                if bm:
                    stmt = "\n".join(lines[idx : min(len(lines), idx + 6)])
                    semi = stmt.find(";")
                    if semi != -1:
                        stmt = stmt[:semi]
                    if bm.group(1) == "furi_string_alloc_printf":
                        vm = re.search(r"([A-Za-z_]\w*)\s*=\s*furi_string_alloc_printf", line)
                        bname = vm.group(1) if vm else None
                    else:
                        after = stmt[bm.end() :]
                        bname = after.split(",", 1)[0].strip().lstrip("&")
                    keys = l10n_re.findall(stmt)
                    cjk = [(k, zh[k]) for k in keys if k in zh and has_non_ascii(zh[k])]
                    if bname:
                        if cjk:
                            cjk_bufs[bname] = cjk
                        else:
                            cjk_bufs.pop(bname, None)

                if cur_font != "Unicode":
                    keys = l10n_re.findall(line)
                    cjk = [(k, zh[k]) for k in keys if k in zh and has_non_ascii(zh[k])]
                    if cjk and (
                        any(fn in line for fn in draw_fns)
                        or "furi_string_alloc_printf" in line
                        or "snprintf" in line
                        or "furi_string_set_str" in line
                        or "const char*" in line
                    ):
                        errors.append(f"[font] {rel}:{al}: non-Unicode font {cur_font} draws CJK {cjk}")
                    elif any(fn in line for fn in draw_fns):
                        for bname, bcjk in cjk_bufs.items():
                            if re.search(r"\b" + re.escape(bname) + r"\b", line):
                                errors.append(
                                    f"[font] {rel}:{al}: non-Unicode font {cur_font} draws CJK buffer {bname} {bcjk}"
                                )
                opens = line.count("{")
                closes = line.count("}")
                for _ in range(opens):
                    stack.append(stack[-1])
                for _ in range(closes):
                    if len(stack) > 1:
                        stack.pop()
                if len(stack) == 1:
                    stack[0] = "Unicode"


def check_clipping_and_boxes(sources, errors):
    funcs = [
        "canvas_set_font",
        "canvas_set_custom_u8g2_font",
        "canvas_draw_str",
        "canvas_draw_str_aligned",
        "elements_draw_fitted_text",
        "elements_text_box",
        "elements_button_left",
        "elements_button_center",
        "elements_button_right",
        "elements_button_bounded",
        "widget_add_string_element",
        "widget_add_string_element_ref",
        "widget_add_text_box_element",
        "widget_add_text_box_element_ref",
        "widget_add_text_scroll_element",
        "widget_add_text_scroll_element_ref",
    ]
    is_12px = lambda f: f in UNICODE_FONTS
    custom_font_allowlist = {"applications/external/flizzer_tracker/view/pattern_editor.c"}

    for path, rel in sources:
        if rel in custom_font_allowlist:
            continue
        code = strip_comments(path.read_text(encoding="utf-8", errors="ignore"))
        portrait = "Vertical" in code
        for base_ln, chunk in split_functions(code):
            chunk_lines = chunk.splitlines()

            def same_branch(l1, l2):
                lo, hi = min(l1, l2) - base_ln, max(l1, l2) - base_ln
                mid = "\n".join(chunk_lines[lo:hi])
                return (
                    "else" not in mid
                    and "case " not in mid
                    and "default:" not in mid
                    and "return" not in mid
                    and "break;" not in mid
                )

            cur_font = "FontSecondary"
            tboxes = []
            btns = []
            for ln, fn, args in parse_calls(chunk, funcs):
                al = base_ln + ln - 1
                if fn == "canvas_set_font" and len(args) >= 2:
                    cur_font = args[1]
                elif fn == "canvas_set_custom_u8g2_font":
                    cur_font = "Custom"
                elif fn == "canvas_draw_str" and len(args) >= 4 and is_12px(cur_font):
                    y = to_int(args[2])
                    if y is not None and 0 <= y < 10:
                        errors.append(f"[clip] top_clip {rel}:{al} y={y}")
                    elif y is not None and y >= 63 and not portrait:
                        errors.append(f"[clip] bot_clip {rel}:{al} y={y}")
                elif fn == "canvas_draw_str_aligned" and len(args) >= 6 and is_12px(cur_font):
                    y, av = to_int(args[2]), args[4]
                    if y is not None:
                        if av == "AlignBottom" and 0 <= y < 10:
                            errors.append(f"[clip] top_clip {rel}:{al} bot_y={y}")
                        elif av == "AlignBottom" and y >= 63 and not portrait:
                            errors.append(f"[clip] bot_clip {rel}:{al} bot_y={y}")
                        elif av == "AlignTop" and y > 52 and not portrait:
                            errors.append(f"[clip] bot_clip {rel}:{al} top_y={y}")
                elif fn == "elements_draw_fitted_text" and len(args) >= 7 and is_12px(cur_font):
                    y, av = to_int(args[2]), args[4]
                    if y is not None:
                        if av == "AlignBottom" and 0 <= y < 10:
                            errors.append(f"[clip] top_clip {rel}:{al} fitted_bot_y={y}")
                        elif av == "AlignTop" and y > 52 and not portrait:
                            errors.append(f"[clip] bot_clip {rel}:{al} fitted_top_y={y}")
                elif fn in ("widget_add_string_element", "widget_add_string_element_ref") and len(args) >= 7:
                    y, av, fnt = to_int(args[2]), args[4], args[5]
                    if is_12px(fnt) and y is not None:
                        if av == "AlignBottom" and 0 <= y < 10:
                            errors.append(f"[clip] top_clip {rel}:{al} widget_bot_y={y}")
                        elif av == "AlignTop" and y > 52 and not portrait:
                            errors.append(f"[clip] bot_clip {rel}:{al} widget_top_y={y}")
                elif fn in (
                    "widget_add_text_box_element",
                    "widget_add_text_box_element_ref",
                    "widget_add_text_scroll_element",
                    "widget_add_text_scroll_element_ref",
                ) and len(args) >= 5:
                    x, y, w, h = to_int(args[1]), to_int(args[2]), to_int(args[3]), to_int(args[4])
                    if x is not None and w is not None and x + w > 128:
                        errors.append(f"[clip] box_overflow {rel}:{al} {fn} x={x}+w={w}")
                    if y is not None and h is not None and y + h > 64:
                        errors.append(f"[clip] box_overflow {rel}:{al} {fn} y={y}+h={h}")
                elif fn == "elements_text_box" and len(args) >= 5:
                    x, y, w, h = to_int(args[1]), to_int(args[2]), to_int(args[3]), to_int(args[4])
                    if x is not None and w is not None and x + w > 128:
                        errors.append(f"[clip] box_overflow {rel}:{al} elements_text_box x={x}+w={w}")
                    if y is not None and h is not None and y + h > 64:
                        errors.append(f"[clip] box_overflow {rel}:{al} elements_text_box y={y}+h={h}")
                    if y is not None and h is not None:
                        tboxes.append((al, y, h))
                elif fn.startswith("elements_button_"):
                    btns.append((al, fn))
            for tal, y, h in tboxes:
                if y + h > 50:
                    for bal, bfn in btns:
                        if same_branch(tal, bal):
                            errors.append(
                                f"[overlap] {rel}:{tal} elements_text_box(y={y},h={h}->bot={y+h}) overlaps {bfn} at L{bal}"
                            )
                            break


def check_pixel_zero_touch(sources, zh_global, zh_by_app, errors, root=ROOT, bdf_glyphs=None):
    glyphs = bdf_glyphs if bdf_glyphs is not None else load_bdf_glyphs(root)

    core_icons = {
        "I_" + path.stem: path
        for path in sorted((root / "assets/icons").rglob("*.png"))
    }
    ext_icons_by_app = {}
    ext_icons_fallback = {}
    for path in sorted((root / "applications/external").rglob("*.png")):
        sym = "I_" + path.stem
        rel = path.relative_to(root).as_posix()
        parts = rel.split("/")
        if len(parts) >= 3:
            app_root = "/".join(parts[:3])
            ext_icons_by_app.setdefault(app_root, {})[sym] = path
        ext_icons_fallback.setdefault(sym, path)
    icon_cache = {}

    def get_icon_ink(sym, rel):
        sym = sym.lstrip("&").strip()
        icon_file = None
        if rel.startswith("applications/external/"):
            app_root = "/".join(rel.split("/")[:3])
            icon_file = ext_icons_by_app.get(app_root, {}).get(sym)
        if not icon_file:
            icon_file = core_icons.get(sym) or ext_icons_fallback.get(sym)
        if not icon_file:
            return None
        key = str(icon_file)
        if key not in icon_cache:
            icon_cache[key] = decode_png_ink(icon_file)
        return icon_cache[key]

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

    def render_text_ink(x, y, ah, av, text_val, multiline=True, bottom=64, max_w=None):
        if multiline and ah == "AlignLeft" and x == 0:
            x = 2
        if max_w is not None:
            avail = max(1, max_w)
        elif ah == "AlignLeft":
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
            if max_w is not None and not multiline:
                clipped = []
                w_acc = 0
                for ch in line:
                    cw = glyph_w(ch)
                    if w_acc + cw > max_w:
                        break
                    clipped.append(ch)
                    w_acc += cw
                line = "".join(clipped)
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
        sl = slot.lower()
        is_left = "left" in sl or sl == "lbtn"
        is_right = "right" in sl or sl == "rbtn"
        bw = str_w(btxt) + (18 if not (is_left or is_right) else 16)
        if is_left:
            return {(bx, by) for bx in range(0, min(63, bw)) for by in range(51, 64)}
        if is_right:
            return {(bx, by) for bx in range(max(65, 128 - bw), 128) for by in range(51, 64)}
        bx0 = max(0, 64 - bw // 2)
        return {(bx, by) for bx in range(bx0, min(128, bx0 + bw)) for by in range(51, 64)}

    for path, rel in sources:
        zh = zh_for_file(rel, zh_global, zh_by_app)

        def resolve_str(expr):
            expr = expr.strip()
            m = re.search(r"L10N(?:_REF)?\s*\(\s*([A-Za-z0-9_]+)\s*\)", expr)
            if m and m.group(1) in zh:
                s = zh[m.group(1)]
                s = re.sub(r"\x1b[#*!cr]", "", s)
                s = re.sub(r"%[-+0# ]*\d*(?:\.\d+)?(?:l|ll|h|z)?[duixX]", "99", s)
                s = re.sub(r"%[-+0# ]*\d*(?:\.\d+)?[fFgG]", "99.9", s)
                s = re.sub(r"%s", "测试", s).replace("%%", "%")
                return s
            m = re.fullmatch(r'"((?:[^"\\]|\\.)*)"', expr)
            if m:
                s = m.group(1).replace("\\n", "\n")
                s = re.sub(r"\x1b[#*!cr]", "", s)
                s = re.sub(r"%[-+0# ]*\d*(?:\.\d+)?(?:l|ll|h|z)?[duixX]", "99", s)
                s = re.sub(r"%[-+0# ]*\d*(?:\.\d+)?[fFgG]", "99.9", s)
                s = re.sub(r"%s", "测试", s).replace("%%", "%")
                return s
            if "locale_resource_text(" in expr:
                return "中文"
            return None

        code = strip_comments(path.read_text(encoding="utf-8", errors="ignore"))
        has_dialog = "dialog_ex_set_" in code
        has_popup = "popup_set_" in code
        has_widget = "widget_add_" in code
        has_canvas = rel not in (
            "applications/services/gui/elements.c",
            "applications/services/gui/canvas.c",
        ) and any(
            k in code
            for k in (
                "canvas_draw_str",
                "elements_multiline_text",
                "elements_draw_fitted_text",
                "elements_text_box",
                "elements_scrollable_text_line",
            )
        )
        if not (has_dialog or has_popup or has_widget or has_canvas):
            continue

        for base_ln, chunk in split_functions(code):
            chunk_lines = chunk.splitlines()

            _pp_paths = []
            _pp_stack = []  # [pp_id, pp_branch]
            _pp_next = 1
            _branch_paths = []
            _stack = []  # [chain_id, branch_idx, kind, start_li]
            _next_id = 1
            _last_popped = None
            _pending_kw = None
            _ret_at_prefix = {}  # path -> first line index with return/wait at that exact path
            _block_exits = set()  # (chain_id, branch_idx) that contain an unconditional return/wait
            _block_span = {}  # (chain_id, branch_idx) -> (start_li, end_li)
            _open_li = {}

            for _li, _line in enumerate(chunk_lines):
                _s = _line.strip()
                # Track preprocessor #if/#ifdef/#ifndef / #elif / #else / #endif
                if _s.startswith("#"):
                    _pp_tok = _s[1:].strip().split(None, 1)[0] if len(_s) > 1 else ""
                    if _pp_tok in ("if", "ifdef", "ifndef"):
                        _pp_stack.append([_pp_next, 0])
                        _pp_next += 1
                    elif _pp_tok in ("elif", "else") and _pp_stack:
                        _pp_stack[-1][1] += 1
                    elif _pp_tok == "endif" and _pp_stack:
                        _pp_stack.pop()
                    _pp_paths.append(tuple((_a, _b) for _a, _b in _pp_stack))
                    _branch_paths.append(tuple((_x[0], _x[1]) for _x in _stack))
                    continue

                _pp_paths.append(tuple((_a, _b) for _a, _b in _pp_stack))
                if _s.startswith("case ") or _s.startswith("default:"):
                    for _si in range(len(_stack) - 1, -1, -1):
                        if _stack[_si][2] == "switch":
                            _stack[_si][1] += 1
                            _ret_at_prefix.pop(tuple((_x[0], _x[1]) for _x in _stack[: _si + 1]), None)
                            break

                _i = 0
                while _i < len(_s) and _s[_i] == "}":
                    if _stack:
                        _last_popped = _stack.pop()
                        _key = (_last_popped[0], _last_popped[1])
                        _block_span[_key] = (_last_popped[3], _li)
                    _i += 1
                _rest = _s[_i:].strip()
                if _rest.startswith("else"):
                    _pending_kw = "else"
                elif _rest.startswith("switch"):
                    _pending_kw = "switch"
                elif _rest.startswith("if"):
                    _pending_kw = "if"

                _cur_path = tuple((_x[0], _x[1]) for _x in _stack)
                _branch_paths.append(_cur_path)

                _is_exit = (
                    _rest.startswith("return")
                    or _rest.startswith("break;")
                    or "furi_thread_flags_wait" in _rest
                    or "furi_delay" in _rest
                )
                if _is_exit:
                    _ret_at_prefix.setdefault(_cur_path, _li)
                    if _stack and _stack[-1][2] in ("if", "block"):
                        _block_exits.add((_stack[-1][0], _stack[-1][1]))

                _j = _i
                while _j < len(_s):
                    _ch = _s[_j]
                    if _ch == "{":
                        if (
                            _pending_kw == "else"
                            and _last_popped is not None
                            and _last_popped[2] == "if"
                        ):
                            _stack.append([_last_popped[0], _last_popped[1] + 1, "if", _li])
                            _last_popped = None
                        else:
                            _kind = _pending_kw if _pending_kw in ("switch", "if") else "block"
                            _stack.append([_next_id, 0, _kind, _li])
                            _next_id += 1
                            _last_popped = None
                        _pending_kw = None
                    elif _ch == "}":
                        if _stack:
                            _last_popped = _stack.pop()
                            _key = (_last_popped[0], _last_popped[1])
                            _block_span[_key] = (_last_popped[3], _li)
                        _pending_kw = None
                    elif _ch == ";" and _pending_kw in ("if", "else"):
                        _pending_kw = None
                    _j += 1

            def same_branch(l1, l2):
                i1, i2 = l1 - base_ln, l2 - base_ln
                if i1 < 0 or i2 < 0 or i1 >= len(_branch_paths) or i2 >= len(_branch_paths):
                    return False
                # Mutually exclusive preprocessor branches (#if/#ifdef/#elif/#else)
                pm1 = dict(_pp_paths[i1])
                for _pid, _pb in _pp_paths[i2]:
                    if _pid in pm1 and pm1[_pid] != _pb:
                        return False
                p1, p2 = _branch_paths[i1], _branch_paths[i2]
                m1 = dict(p1)
                for _cid, _bidx in p2:
                    if _cid in m1 and m1[_cid] != _bidx:
                        return False
                # Prefix requirement: both unconditional, or one is ancestor of the other
                if not (p1[: len(p2)] == p2 or p2[: len(p1)] == p1):
                    return False
                lo, hi = min(i1, i2), max(i1, i2)
                common = p1 if len(p1) <= len(p2) else p2
                # Direct return/wait at a shared prefix between lo and hi
                for _k in range(len(common) + 1):
                    _pref = common[:_k]
                    if _pref in _ret_at_prefix and lo <= _ret_at_prefix[_pref] < hi:
                        return False
                # Check if an earlier-closed early-exit child block sits strictly between
                # lo and hi at the exact common prefix (i.e. `if(err) { draw(); return; } draw2();`)
                #Wait: if `l1` or `l2` is INSIDE an early-exit block, it ONLY conflicts with
                #ancestor lines drawn BEFORE that block started (not after it returned!).
                for (_key, (_bs, _be)) in _block_span.items():
                    if _key not in _block_exits:
                        continue
                    # Only matters when one line is inside this exiting block and the other is strictly after it
                    in1 = _key in p1
                    in2 = _key in p2
                    if in1 and not in2 and i2 > _be:
                        return False
                    if in2 and not in1 and i1 > _be:
                        return False
                # Handle adjacent braceless single-statement `if(cond) stmt1; else stmt2;`
                if 0 < hi - lo <= 3:
                    _mid_s = " ".join(chunk_lines[lo + 1 : hi]).strip()
                    if _mid_s.startswith("else") and "{" not in _mid_s and "}" not in _mid_s:
                        _prev_s = chunk_lines[lo - 1].strip() if lo > 0 else ""
                        if _prev_s.startswith("if(") or _prev_s.startswith("if ("):
                            return False
                return True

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
                            txt = resolve_str(args[1])
                            xs, ys = to_ints(args[2]), to_ints(args[3])
                            ahs, avs = to_aligns(args[4]), to_aligns(args[5])
                            if txt and xs and ys and ahs and avs:
                                variants = []
                                for bi in range(max(len(xs), len(ys), len(ahs), len(avs))):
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
                            ic = get_icon_ink(args[3], rel)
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
                                msg = f"[pixel] {kind} hdr-icon {rel}:{h[0]} {h[2]!r}@{h[4]} vs {ic[1]} ov={len(h[1] & ic[2])} touch={len(dilate1(h[1]) & ic[2])}"
                                if msg not in seen:
                                    seen.add(msg)
                                    errors.append(msg)
                        for t in [txts[-1]] if txts else []:
                            if dilate1(t[1]) & ic[2]:
                                msg = f"[pixel] {kind} body-icon {rel}:{t[0]} {t[2]!r}@{t[4]} vs {ic[1]} ov={len(t[1] & ic[2])} touch={len(dilate1(t[1]) & ic[2])}"
                                if msg not in seen:
                                    seen.add(msg)
                                    errors.append(msg)
                    if hdrs and txts:
                        h, t = hdrs[-1], txts[-1]
                        if dilate1(h[1]) & t[1]:
                            msg = f"[pixel] {kind} hdr-body {rel}:{h[0]}&{t[0]} {h[2]!r} vs {t[2]!r} touch={len(dilate1(h[1]) & t[1])}"
                            if msg not in seen:
                                seen.add(msg)
                                errors.append(msg)
                    for b in btns:
                        for t in txts:
                            if dilate1(t[1]) & b[2]:
                                msg = f"[pixel] {kind} body-btn {rel}:{t[0]} {t[2]!r} lines={t[3]} vs {b[1]} touch={len(dilate1(t[1]) & b[2])}"
                                if msg not in seen:
                                    seen.add(msg)
                                    errors.append(msg)
                    if rel != "applications/services/dialogs/dialogs_module_message.c":
                        for i_a in range(len(btns)):
                            for i_b in range(i_a + 1, len(btns)):
                                if btns[i_a][1] != btns[i_b][1] and (dilate1(btns[i_a][2]) & btns[i_b][2]):
                                    msg = f"[pixel] {kind} btn-btn {rel}:{btns[i_a][0]}&{btns[i_b][0]} {btns[i_a][1]} vs {btns[i_b][1]} touch={len(dilate1(btns[i_a][2]) & btns[i_b][2])}"
                                    if msg not in seen:
                                        seen.add(msg)
                                        errors.append(msg)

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
                        "widget_reset",
                        "widget_add_button_element",
                        "widget_add_button_element_ref",
                    ],
                )
                texts, icons, frames, btns = [], [], [], []
                for ln, fn, args in calls:
                    al = base_ln + ln - 1
                    if fn == "widget_reset":
                        texts.clear()
                        icons.clear()
                        frames.clear()
                        btns.clear()
                        continue
                    if "string" in fn and len(args) >= 7:
                        xs, ys = to_ints(args[1]), to_ints(args[2])
                        ahs, avs = to_aligns(args[3]), to_aligns(args[4])
                        fnt = args[5].strip()
                        txt = resolve_str(args[6])
                        if xs and ys and ahs and avs and txt and fnt in UNICODE_FONTS:
                            ink, ls = render_text_ink(xs[0], ys[0], ahs[0], avs[0], txt, "multiline" in fn)
                            texts.append((al, ink, txt, ls))
                    elif "icon" in fn and len(args) >= 4:
                        xs, ys = to_ints(args[1]), to_ints(args[2])
                        ic = get_icon_ink(args[3], rel)
                        if xs and ys and ic:
                            icons.append((al, args[3], {(xs[0] + ix, ys[0] + iy) for ix, iy in ic[2]}))
                    elif "frame" in fn and len(args) >= 5:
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
                            errors.append(
                                f"[pixel] Widget txt-icon {rel}:{t[0]} {t[2]!r} vs {ic[1]} ov={len(t[1] & ic[2])} touch={len(d1 & ic[2])}"
                            )
                    for fr in frames:
                        if same_branch(t[0], fr[0]) and (d1 & fr[2]):
                            errors.append(
                                f"[pixel] Widget txt-frame {rel}:{t[0]} {t[2]!r} vs {fr[1]} ov={len(t[1] & fr[2])} touch={len(d1 & fr[2])}"
                            )
                    for b in btns:
                        if same_branch(t[0], b[0]) and (d1 & b[2]):
                            errors.append(
                                f"[pixel] Widget txt-btn {rel}:{t[0]} {t[2]!r} lines={t[3]} vs {b[1]} touch={len(d1 & b[2])}"
                            )
                for idx_a in range(len(texts)):
                    for idx_b in range(idx_a + 1, len(texts)):
                        if same_branch(texts[idx_a][0], texts[idx_b][0]) and (
                            dilate1(texts[idx_a][1]) & texts[idx_b][1]
                        ):
                            errors.append(
                                f"[pixel] Widget txt-txt {rel}:{texts[idx_a][0]}&{texts[idx_b][0]} {texts[idx_a][2]!r} vs {texts[idx_b][2]!r} touch={len(dilate1(texts[idx_a][1]) & texts[idx_b][1])}"
                            )
                for idx_a in range(len(btns)):
                    for idx_b in range(idx_a + 1, len(btns)):
                        if (
                            btns[idx_a][1] != btns[idx_b][1]
                            and same_branch(btns[idx_a][0], btns[idx_b][0])
                            and (dilate1(btns[idx_a][2]) & btns[idx_b][2])
                        ):
                            errors.append(
                                f"[pixel] Widget btn-btn {rel}:{btns[idx_a][0]}&{btns[idx_b][0]} {btns[idx_a][1]} vs {btns[idx_b][1]} touch={len(dilate1(btns[idx_a][2]) & btns[idx_b][2])}"
                            )

            if has_canvas and any(
                k in chunk
                for k in (
                    "canvas_draw_str",
                    "elements_multiline_text",
                    "elements_draw_fitted_text",
                    "elements_text_box",
                    "elements_scrollable_text_line",
                )
            ):
                buf_map = {}
                calls = parse_calls(
                    chunk,
                    [
                        "snprintf",
                        "strlcpy",
                        "furi_string_printf",
                        "furi_string_set",
                        "furi_string_set_str",
                        "canvas_set_font",
                        "canvas_set_color",
                        "canvas_invert_color",
                        "canvas_draw_box",
                        "canvas_draw_rbox",
                        "canvas_draw_str",
                        "canvas_draw_str_aligned",
                        "elements_multiline_text",
                        "elements_multiline_text_aligned",
                        "elements_draw_fitted_text",
                        "elements_scrollable_text_line",
                        "canvas_draw_icon",
                        "canvas_draw_frame",
                        "canvas_draw_rframe",
                        "elements_frame",
                        "elements_bold_rounded_frame",
                        "canvas_draw_line",
                        "elements_bubble",
                        "elements_button_left",
                        "elements_button_center",
                        "elements_button_right",
                        "elements_button_bounded",
                    ],
                )
                texts, others, btn_items = [], [], []
                cur_font, cur_color = "FontSecondary", "ColorBlack"
                for ln, fn, args in calls:
                    al = base_ln + ln - 1
                    if fn in ("snprintf", "strlcpy", "furi_string_printf", "furi_string_set", "furi_string_set_str") and len(args) >= 2:
                        fmt = resolve_str(args[2] if fn == "snprintf" else args[1])
                        if fmt:
                            buf_map[args[0].strip()] = fmt
                        continue
                    if fn == "canvas_set_font" and len(args) >= 2:
                        cur_font = args[1]
                    elif fn == "canvas_set_color" and len(args) >= 2:
                        cur_color = args[1]
                    elif fn == "canvas_invert_color":
                        cur_color = "ColorWhite" if cur_color == "ColorBlack" else "ColorBlack"
                    elif cur_color == "ColorWhite" and fn in ("canvas_draw_box", "canvas_draw_rbox") and len(args) >= 5:
                        xs, ys, ws, hs = to_ints(args[1]), to_ints(args[2]), to_ints(args[3]), to_ints(args[4])
                        if xs and ys and ws and hs:
                            rx0, ry0, rx1, ry1 = xs[0], ys[0], xs[0] + ws[0], ys[0] + hs[0]
                            new_others = []
                            for oal, olbl, opts in others:
                                if same_branch(oal, al):
                                    rem = {(px, py) for px, py in opts if not (rx0 <= px < rx1 and ry0 <= py < ry1)}
                                    if rem:
                                        new_others.append((oal, olbl, rem))
                                else:
                                    new_others.append((oal, olbl, opts))
                            others = new_others
                    elif cur_color == "ColorBlack" and cur_font in UNICODE_FONTS:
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
                        elif fn == "elements_draw_fitted_text" and len(args) >= 7:
                            xs, ys = to_ints(args[1]), to_ints(args[2])
                            ahs, avs = to_aligns(args[3]), to_aligns(args[4])
                            mws = to_ints(args[5])
                            txt = resolve_str(args[6]) or buf_map.get(args[6].strip())
                            if xs and ys and ahs and avs and mws and txt:
                                ink, _ = render_text_ink(
                                    xs[0], ys[0], ahs[0], avs[0], txt, False, max_w=mws[0]
                                )
                                texts.append((al, fn, ink, txt))
                        elif fn == "elements_scrollable_text_line" and len(args) >= 5:
                            xs, ys, ws = to_ints(args[1]), to_ints(args[2]), to_ints(args[3])
                            txt = resolve_str(args[4]) or buf_map.get(args[4].strip())
                            if xs and ys and ws and txt:
                                ink, _ = render_text_ink(
                                    xs[0], ys[0], "AlignLeft", "AlignBottom", txt, False, max_w=ws[0]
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
                            ic = get_icon_ink(args[3], rel)
                            if xs and ys and ic and not (ic[0] >= 120 and ic[1] >= 50):
                                others.append((al, args[3], {(xs[0] + ix, ys[0] + iy) for ix, iy in ic[2]}))
                        elif fn in (
                            "canvas_draw_frame",
                            "canvas_draw_rframe",
                            "elements_frame",
                            "elements_bold_rounded_frame",
                        ) and len(args) >= 5:
                            if fn == "elements_bold_rounded_frame":
                                _xs, _ys, _ws, _hs = to_ints(args[1]), to_ints(args[2]), to_ints(args[3]), to_ints(args[4])
                                if _xs and _ys and _ws and _hs:
                                    _rx0, _ry0, _rx1, _ry1 = _xs[0], _ys[0], _xs[0] + _ws[0], _ys[0] + _hs[0]
                                    _nt = []
                                    for tal, tfn, tink, ttxt in texts:
                                        if same_branch(tal, al):
                                            rem = {(px, py) for px, py in tink if not (_rx0 - 1 <= px <= _rx1 and _ry0 - 1 <= py <= _ry1)}
                                            if rem:
                                                _nt.append((tal, tfn, rem, ttxt))
                                        else:
                                            _nt.append((tal, tfn, tink, ttxt))
                                    texts = _nt
                                    _no = []
                                    for oal, olbl, opts in others:
                                        if same_branch(oal, al):
                                            rem = {(px, py) for px, py in opts if not (_rx0 - 1 <= px <= _rx1 and _ry0 - 1 <= py <= _ry1)}
                                            if rem:
                                                _no.append((oal, olbl, rem))
                                        else:
                                            _no.append((oal, olbl, opts))
                                    others = _no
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
                                    others.append((al, f"line({x1[0]},{y1[0]},{x2[0]},{y2[0]})", pts))
                        elif fn in ("elements_button_left", "elements_button_center", "elements_button_right") and len(args) >= 2:
                            btxt = resolve_str(args[1]) or "XXXX"
                            bpts = button_pts(fn, btxt)
                            slot = "left" if "left" in fn else ("right" if "right" in fn else "center")
                            others.append((al, fn, bpts))
                            btn_items.append((al, slot, btxt, bpts))
                        elif fn == "elements_button_bounded" and len(args) >= 4:
                            btxt = resolve_str(args[1]) or "XXXX"
                            balign = args[2].strip()
                            slot = "left" if "Left" in balign else ("right" if "Right" in balign else "center")
                            bpts = button_pts(slot, btxt)
                            others.append((al, fn, bpts))
                            btn_items.append((al, slot, btxt, bpts))
                for t in texts:
                    d1 = dilate1(t[2])
                    for o in others:
                        if same_branch(t[0], o[0]) and (d1 & o[2]):
                            errors.append(
                                f"[pixel] Canvas {rel}:{t[0]} {t[3]!r} vs {o[1]} ov={len(t[2] & o[2])} touch={len(d1 & o[2])}"
                            )
                for idx_a in range(len(texts)):
                    for idx_b in range(idx_a + 1, len(texts)):
                        if same_branch(texts[idx_a][0], texts[idx_b][0]) and (
                            dilate1(texts[idx_a][2]) & texts[idx_b][2]
                        ):
                            errors.append(
                                f"[pixel] Canvas txt-txt {rel}:{texts[idx_a][0]}&{texts[idx_b][0]} {texts[idx_a][3]!r} vs {texts[idx_b][3]!r} touch={len(dilate1(texts[idx_a][2]) & texts[idx_b][2])}"
                            )
                for idx_a in range(len(btn_items)):
                    for idx_b in range(idx_a + 1, len(btn_items)):
                        ba, bb = btn_items[idx_a], btn_items[idx_b]
                        if (
                            ba[1] != bb[1]
                            and same_branch(ba[0], bb[0])
                            and (dilate1(ba[3]) & bb[3])
                        ):
                            errors.append(
                                f"[pixel] Canvas btn-btn {rel}:{ba[0]}&{bb[0]} {ba[1]}({ba[2]!r}) vs {bb[1]}({bb[2]!r}) touch={len(dilate1(ba[3]) & bb[3])}"
                            )




def check_l10n_aliasing(sources, errors):
    """Flag external-app functions caching L10N() into const char* across >= 6 later lookups."""
    bind_re = re.compile(r"\b(?:const\s+)?char\s*\*\s*([A-Za-z_][A-Za-z0-9_]*)\s*=\s*L10N\s*\(")
    lookup_re = re.compile(r"\b(?:L10N|locale_resource_text)\s*\(")
    for path, rel in sources:
        if not rel.startswith("applications/external/"):
            continue
        code = strip_comments(path.read_text(encoding="utf-8", errors="ignore"))
        if "L10N(" not in code:
            continue
        for base_ln, chunk in split_functions(code):
            lines = chunk.splitlines()
            for idx, line in enumerate(lines):
                m = bind_re.search(line)
                if not m:
                    continue
                var = m.group(1)
                var_re = re.compile(rf"\b{re.escape(var)}\b")
                assign_re = re.compile(rf"\b{re.escape(var)}\s*=\s*")
                lookups = 0
                for j in range(idx + 1, len(lines)):
                    lj = lines[j]
                    if assign_re.search(lj):
                        if "L10N(" in lj:
                            lookups = 0
                            continue
                        break
                    if var_re.search(lj) and lookups >= 6:
                        errors.append(
                            f"[l10n] {rel}:{base_ln + idx}->{base_ln + j} {var!r} cached from L10N() across {lookups} intervening lookups; use L10N_REF()"
                        )
                        break
                    lookups += len(lookup_re.findall(lj))


def check_tight_dynamic_y(sources, errors):
    """Flag tight y += 8..11 increments between localized draws under 12px Unicode fonts."""
    y_inc_re = re.compile(r"\by\s*\+=\s*(8|9|10|11)\b")
    draw_re = re.compile(r"\b(?:canvas_draw_str|canvas_draw_str_aligned|elements_draw_fitted_text|elements_scrollable_text_line)\s*\(")
    for path, rel in sources:
        code = strip_comments(path.read_text(encoding="utf-8", errors="ignore"))
        if "y +=" not in code and "y+=" not in code:
            continue
        if not draw_re.search(code):
            continue
        for base_ln, chunk in split_functions(code):
            cur_font = "FontSecondary"
            lines = chunk.splitlines()
            prev_l10n_draw = None
            for idx, line in enumerate(lines):
                mf = re.search(r"canvas_set_font\s*\([^,]+,\s*([A-Za-z0-9_]+)\s*\)", line)
                if mf:
                    cur_font = mf.group(1)
                if re.search(r"\b(?:else|case\s|default:|break;|return\b|\})", line):
                    if "else" in line or "case " in line or "default:" in line:
                        prev_l10n_draw = None
                if cur_font in UNICODE_FONTS and draw_re.search(line):
                    if ("L10N(" in line or "locale_resource_text(" in line) and re.search(r",\s*y\s*,", line):
                        prev_l10n_draw = (base_ln + idx, cur_font)
                    elif prev_l10n_draw and re.search(r",\s*y\s*,", line):
                        prev_l10n_draw = None
                mi = y_inc_re.search(line)
                if mi and prev_l10n_draw and cur_font in UNICODE_FONTS:
                    # Check if the next draw within 5 lines also draws localized text at y
                    for j in range(idx + 1, min(len(lines), idx + 6)):
                        if "canvas_set_font(" in lines[j] and not any(f in lines[j] for f in UNICODE_FONTS):
                            break
                        if draw_re.search(lines[j]) and re.search(r",\s*y\s*,", lines[j]) and (
                            "L10N(" in lines[j] or "locale_resource_text(" in lines[j]
                        ):
                            errors.append(
                                f"[layout] {rel}:{base_ln + idx} y += {mi.group(1)} between localized draws (L{prev_l10n_draw[0]} & L{base_ln + j}) under {cur_font}; need >= 12px"
                            )
                            break
                    prev_l10n_draw = None


def run_all_checks(root=ROOT):
    errors = []
    cl_errors = []
    catalogs, firmware = cl.collect_catalogs(cl_errors)
    if cl_errors and not catalogs:
        return cl_errors
    bdf_glyphs = load_bdf_glyphs(root)
    glyphs = {cp: (None, info[0]) for cp, info in bdf_glyphs.items()}
    cl.check_animation_captions(glyphs, cl_errors)
    cl.check_infrared_assets(cl_errors)
    for catalog in catalogs:
        for tag, language in catalog.languages.items():
            for key, value in language.messages.items():
                missing = {ch for ch in value if ord(ch) >= 128 and ord(ch) not in glyphs}
                if missing and tag in (cl.DEFAULT_LANGUAGE, cl.CHINESE):
                    cl_errors.append(
                        f"{catalog.directory}/{tag}/{key}: characters missing from FusionPixel12: {''.join(sorted(missing))}"
                    )
    for path in cl.source_files(catalogs):
        cl.check_source(path, cl.resources_for(path, catalogs, firmware), cl_errors)
    errors.extend(f"[i18n] {e}" for e in cl_errors)

    sources = list(iter_sources(root))
    zh_global, zh_by_app = load_zh_maps(root)
    check_non_unicode_fonts(sources, zh_global, zh_by_app, errors)
    check_clipping_and_boxes(sources, errors)
    check_pixel_zero_touch(sources, zh_global, zh_by_app, errors, root, bdf_glyphs=bdf_glyphs)
    check_l10n_aliasing(sources, errors)
    check_tight_dynamic_y(sources, errors)
    return errors


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--stamp", type=Path, default=None, help="Write stamp file on success")
    ap.add_argument("--summary", action="store_true", help="Print category counts only")
    args = ap.parse_args()

    errors = run_all_checks(ROOT)
    if errors:
        cats = {}
        for e in errors:
            c = e.split("]", 1)[0] + "]"
            cats[c] = cats.get(c, 0) + 1
        if not args.summary:
            print("\n".join(errors), file=sys.stderr)
        print(f"UI integrity check FAILED: {len(errors)} violation(s) {cats}", file=sys.stderr)
        return 1

    if args.stamp:
        args.stamp.parent.mkdir(parents=True, exist_ok=True)
        args.stamp.write_text("ok\n", encoding="utf-8")
    print("UI integrity check PASSED: 0 violations (i18n, font, clip/box, pixel zero-touch).")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
