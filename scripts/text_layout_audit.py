"""Measure known FusionPixel12 text placements and account for draws that need screen review."""

import re
from collections import Counter
from functools import lru_cache

from check_locale import FORMAT, ROOT, STYLE, argument_spans, string_groups
from generate_unicode_font import read_bdf
from locale_resources import DEFAULT_LANGUAGE

# Calls with a fixed-size area or a literal drawing anchor. Indexes refer to
# the arguments of the call. Anchors use the 128-pixel maximum display width.
BOXES = {
    "elements_text_box": (3, 4, "wrap"),
    "elements_draw_fitted_text": (5, None, "scroll"),
    "elements_draw_scroll_text": (4, None, "scroll"),
    "widget_add_text_box_element": (3, 4, "wrap"),
    "widget_add_text_scroll_element": (3, None, "wrap"),
    "elements_scrollable_text_line": (3, None, "scroll"),
    "elements_scrollable_text_line_centered": (3, None, "scroll"),
    "button_panel_add_centered_label": (3, None, "scroll"),
    "button_panel_add_text_item": (6, 7, "line"),
}
ANCHORS = {
    "canvas_draw_str": (1, None, "raw"),
    "canvas_draw_str_aligned": (1, 3, "raw"),
    "elements_multiline_text": (1, None, "raw"),
    "elements_multiline_text_aligned": (1, 3, "wrap"),
    "elements_multiline_text_bounded": (1, 3, "wrap"),
    "elements_multiline_text_framed": (1, None, "raw"),
    "widget_add_string_element": (1, 3, "scroll"),
    "widget_add_string_multiline_element": (1, 3, "wrap"),
    "dialog_message_set_header": (2, 4, "wrap"),
    "dialog_message_set_text": (2, 4, "wrap"),
    "dialog_ex_set_header": (2, 4, "wrap"),
    "dialog_ex_set_text": (2, 4, "wrap"),
    "popup_set_header": (2, 4, "wrap"),
    "popup_set_text": (2, 4, "wrap"),
}
LITERAL_PLACEMENT = re.compile(r"-?\d+")
RESOURCE = re.compile(r"L10N(?:_REF|_RESOURCE)?\((\w+)\)")
FONTS = {"FontPrimary", "FontSecondary", "FontCompact"}


def expression(tokens, args, argument):
    if argument is None or argument >= len(args):
        return ""
    return "".join(token.group() for token in tokens[slice(*args[argument])])


def number(tokens, args, argument):
    value = expression(tokens, args, argument)
    return int(value) if LITERAL_PLACEMENT.fullmatch(value) else None


def measure_area(function, tokens, args):
    if function in BOXES:
        width_arg, height_arg, mode = BOXES[function]
        return number(tokens, args, width_arg), number(tokens, args, height_arg), mode
    if function in ANCHORS:
        x_arg, align_arg, mode = ANCHORS[function]
        x = number(tokens, args, x_arg)
        if x is None or not 0 <= x <= 128:
            return None, None, mode
        align = expression(tokens, args, align_arg) if align_arg is not None else "AlignLeft"
        width = {"AlignLeft": 128 - x, "AlignCenter": 2 * min(x, 128 - x), "AlignRight": x}
        return width.get(align), None, mode
    return None, None, "control"


class TextLayoutAudit:
    def __init__(self, firmware, catalogs):
        self.font = read_bdf(ROOT / "assets/fonts/FusionPixel12.bdf")
        self.firmware = firmware
        self.app_catalogs = {catalog.directory.parent: catalog for catalog in catalogs
                             if catalog.scope == "app"}
        self.seen = set()
        self.files = {}

    def catalog_for(self, source):
        for parent in (source.with_suffix(""), *source.parents):
            if parent in self.app_catalogs:
                return self.app_catalogs[parent]
        return self.firmware

    @lru_cache(maxsize=8192)
    def measure(self, text, width):
        # Explicit line breaks represent intended vertical placement. Width is
        # advance-based, like the on-device wrapping helper.
        if re.search(FORMAT, text.replace("%%", "")) or "\x1b*" in text:
            return None
        text = STYLE.sub("", text).replace("%%", "%")
        advances = []
        for line in text.split("\n"):
            glyphs = [self.font.get(ord(char)) for char in line]
            if None in glyphs:
                return None
            advances.append([
                max(glyph[1], max(0, glyph[4]) + glyph[2])
                if ord(character) >= 0x80 and glyph[2] else glyph[1]
                for character, glyph in zip(line, glyphs)
            ])

        lines = 0
        for line in advances:
            used = 0
            lines += 1
            for advance in line:
                if used and used + advance > width:
                    used = 0
                    lines += 1
                used += advance
        return max(map(sum, advances)), lines, max((max(line, default=0) for line in advances), default=0)

    def record_source(self, path, source, tokens, ui_arguments):
        relative = path.relative_to(ROOT).as_posix()
        if relative in self.seen:
            return
        self.seen.add(relative)
        catalog = self.catalog_for(path)
        counts = Counter()
        flags = []
        fonts = [None]
        for index, token in enumerate(tokens[:-1]):
            function = token.group()
            if function == "{":
                fonts.append(fonts[-1])
            elif function == "}" and len(fonts) > 1:
                fonts.pop()

            arguments = ui_arguments.get(function)
            if function != "canvas_set_font" and arguments is None:
                continue
            if tokens[index + 1].group() != "(":
                continue
            args = argument_spans(tokens, index + 1)
            if not args or (args[-1][1] + 1 < len(tokens) and
                            tokens[args[-1][1] + 1].group() == "{"):
                continue
            if function == "canvas_set_font":
                fonts[-1] = expression(tokens, args, 1)
                continue

            base = function.removesuffix("_ref")
            kind = "fixed"
            width, height, mode = measure_area(base, tokens, args)
            if mode == "control":
                kind = "control_budget"
            elif width is None or width <= 0:
                kind = "runtime_geometry"
            elif base.startswith(("canvas_", "elements_multiline", "elements_scrollable")):
                if fonts[-1] not in FONTS:
                    kind = "runtime_font"
            elif base.startswith(("widget_add_string", "button_panel_add_centered_label")):
                font_arg = 5 if base.startswith("widget_") else 4
                if expression(tokens, args, font_arg) not in FONTS:
                    kind = "runtime_font"

            for arg in arguments:
                if arg >= len(args):
                    continue
                value = expression(tokens, args, arg)
                if value in ("NULL", "nullptr", "(LocaleResource){0}") or not value:
                    continue
                resource = RESOURCE.fullmatch(value)
                if resource and resource[1] in catalog.default:
                    texts = {
                        tag: language.messages.get(resource[1], catalog.default[resource[1]])
                        for tag, language in catalog.languages.items()
                    }
                elif all(t.lastgroup == "string" for t in tokens[slice(*args[arg])]):
                    texts = {DEFAULT_LANGUAGE: next(string_groups(tokens, *args[arg]))[1]}
                else:
                    counts["runtime_text"] += 1
                    continue
                if kind != "fixed":
                    counts[kind] += len(texts)
                    continue

                for tag, text in texts.items():
                    if not text:
                        continue
                    metrics = self.measure(text, width)
                    if metrics is None:
                        counts["runtime_text"] += 1
                        continue
                    pixels, lines, widest_glyph = metrics
                    counts["measured"] += 1
                    result = None
                    paginates = base in ("elements_text_box", "widget_add_text_box_element") and (
                        expression(tokens, args, 8) == "true"
                    )
                    if widest_glyph > width or (height is not None and 12 * lines > height and
                                                not paginates):
                        result = "exceeds_area"
                    elif pixels > width:
                        result = {"raw": "edge_overflow", "line": "shortened",
                                  "wrap": "wrapped", "scroll": None}[mode]
                    elif mode in ("raw", "line", "scroll") and base not in (
                        "elements_multiline_text", "elements_multiline_text_framed"
                    ) and "\n" in text:
                        result = "multiline_in_single_line"
                    if result:
                        counts[result] += 1
                        flags.append({
                            "line": source.count("\n", 0, token.start()) + 1,
                            "function": function,
                            "language": tag,
                            "key": resource[1] if resource else None,
                            "result": result,
                            "widest_line_px": pixels,
                            "width_px": width,
                            "height_px": height,
                            "wrapped_lines": lines,
                        })
        if counts:
            self.files[relative] = {"counts": dict(counts), "findings": flags}

    def report(self, catalogs):
        total = Counter(source_files_scanned=len(self.seen))
        for data in self.files.values():
            total.update(data["counts"])
        return {
            "summary": dict(total),
            "catalogs": {
                catalog.directory.relative_to(ROOT).as_posix(): {
                    tag: len(lang.messages) for tag, lang in sorted(catalog.languages.items())
                }
                for catalog in catalogs
            },
            "source": self.files,
        }


def overflow_counts(report):
    """Count regressions by resource and placement even if source lines move."""
    checked = {"edge_overflow", "exceeds_area", "multiline_in_single_line"}
    return Counter(
        (path, finding["function"], finding["language"], finding["key"], finding["result"])
        for path, data in report["source"].items()
        for finding in data["findings"]
        if finding["result"] in checked
    )
