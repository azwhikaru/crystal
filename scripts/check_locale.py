#!/usr/bin/env python3
"""Validate localization catalogs and audit direct UI text arguments."""

import re
import sys
from pathlib import Path

from generate_zpix import read_bdf
from locale_resources import CHINESE, C_STRING, DEFAULT_LANGUAGE, FORMAT as LOCALE_FORMAT, decode_c_string, discover_catalogs, merge_catalogs

ROOT = Path(__file__).resolve().parents[1]
CATALOG = ROOT / "applications"
FORMAT = LOCALE_FORMAT.pattern
HAN = r"[\u3400-\u4DBF\u4E00-\u9FFF\uF900-\uFAFF]"
STYLE = re.compile(r"\x1b[#*!cr]")
MISSING_SPACE = re.compile(
    r"(?<=" + HAN + r")(?=[A-Za-z0-9]|" + FORMAT + r")|(?<=[A-Za-z0-9])(?=" + HAN + r")"
)
TOKENS = re.compile(
    r"(?P<skip>\s+|//[^\r\n]*|/\*.*?\*/)|(?P<string>"
    + C_STRING
    + r")|(?P<char>'(?:\\[\s\S]|[^'\\])*')|(?P<id>[A-Za-z_][A-Za-z_0-9]*)|(?P<other>.)",
    re.S,
)

# Zero-based text argument indices, restricted to APIs whose text is displayed.
UI_TEXT_ARGUMENTS = {
    "menu_add_item": (1,),
    "archive_menu_add_item_ref": (1,),
    "submenu_add_item": (1,),
    "submenu_add_item_ex": (1,),
    "submenu_add_lockable_item": (1, 6),
    "submenu_change_item_label": (2,),
    "submenu_set_header": (1,),
    "variable_item_list_add": (1,),
    "variable_item_list_set_header": (1,),
    "variable_item_set_item_label": (1,),
    "variable_item_set_locked": (2,),
    "variable_item_set_current_value_text": (1,),
    "button_menu_add_item": (1,),
    "button_menu_set_header": (1,),
    "button_panel_add_label": (4,),
    "canvas_draw_str": (3,),
    "canvas_draw_str_aligned": (5,),
    "canvas_string_width": (1,),
    "dialog_message_set_header": (1,),
    "dialog_message_set_text": (1,),
    "dialog_message_set_buttons": (1, 2, 3),
    "dialog_message_show_storage_error": (1,),
    "dialog_ex_set_header": (1,),
    "dialog_ex_set_text": (1,),
    "dialog_ex_set_left_button_text": (1,),
    "dialog_ex_set_center_button_text": (1,),
    "dialog_ex_set_right_button_text": (1,),
    "popup_set_header": (1,),
    "popup_set_text": (1,),
    "text_input_set_header_text": (1,),
    "number_input_set_header_text": (1,),
    "byte_input_set_header_text": (1,),
    "text_box_set_text": (1,),
    "widget_add_string_element": (6,),
    "widget_add_string_multiline_element": (6,),
    "widget_add_text_box_element": (7,),
    "widget_add_text_scroll_element": (5,),
    "widget_element_text_box_set_text": (1,),
    "widget_add_button_element": (2,),
    "elements_multiline_text_aligned": (5,),
    "elements_multiline_text": (3,),
    "elements_multiline_text_framed": (3,),
    "elements_text_box": (7,),
    "elements_progress_bar_with_text": (5,),
    "elements_button_left": (1,),
    "elements_button_right": (1,),
    "elements_button_center": (1,),
    "elements_button_up": (1,),
    "elements_button_down": (1,),
    "desktop_view_pin_input_set_label_primary": (3,),
    "desktop_view_pin_input_set_label_secondary": (3,),
    "desktop_view_pin_input_set_label_tertiary": (3,),
    "desktop_view_pin_input_set_label_button": (1,),
    "infrared_show_error_message": (1,),
    "infrared_debug_view_set_text": (1,),
    "infrared_move_view_add_item": (1,),
    "subghz_read_raw_set_status": (1,),
    "dict_attack_set_header": (1,),
    "subghz_view_transmitter_button_right": (1,),
}

UI_TEXT_ARGUMENTS.update({
    f"{name}_ref": arguments for name, arguments in list(UI_TEXT_ARGUMENTS.items())
    if name in {
        "menu_add_item", "submenu_add_item", "submenu_add_item_ex", "submenu_set_header",
        "submenu_add_lockable_item", "variable_item_list_set_header", "variable_item_set_item_label",
        "variable_item_set_locked",
        "variable_item_list_add", "popup_set_header", "popup_set_text",
        "button_menu_add_item", "button_menu_set_header", "button_panel_add_label",
        "dialog_message_set_header", "dialog_message_set_text", "dialog_message_set_buttons",
        "dialog_message_show_storage_error", "text_input_set_header_text", "byte_input_set_header_text",
        "number_input_set_header_text",
        "dialog_ex_set_header", "dialog_ex_set_text", "dialog_ex_set_left_button_text",
        "dialog_ex_set_center_button_text", "dialog_ex_set_right_button_text",
        "widget_add_string_element", "widget_add_string_multiline_element", "widget_add_text_box_element",
        "widget_add_text_scroll_element", "widget_add_button_element",
        "desktop_view_pin_input_set_label_primary", "desktop_view_pin_input_set_label_secondary",
        "desktop_view_pin_input_set_label_tertiary", "desktop_view_pin_input_set_label_button"
    }
})
UI_TEXT_ARGUMENTS["variable_item_set_current_value_ref"] = (1,)


def collect_catalogs(errors):
    try:
        catalogs = discover_catalogs(CATALOG)
        firmware = merge_catalogs(c for c in catalogs if c.scope == "firmware")
    except ValueError as error:
        errors.append(str(error))
        return [], {}
    for catalog in catalogs:
        chinese = catalog.languages.get(CHINESE)
        if not chinese:
            continue
        for key, zh in chinese.messages.items():
            if any(MISSING_SPACE.search(part) for part in re.split(r"(\x1b.)", zh)[::2]):
                errors.append(f"{catalog.directory}/{key}: missing space between Chinese and Latin text")
    return catalogs, firmware.default


def resources_for(path, catalogs, firmware):
    # A shared source file can be compiled by several manifests (for example,
    # the NFC CLI plugin). FBT validates each generated domain header.
    plugin_catalog = path.with_suffix("") / "locales"
    for catalog in catalogs:
        if catalog.scope == "app" and catalog.directory == plugin_catalog:
            return catalog.default
    parents = [catalog for catalog in catalogs if catalog.scope == "app" and
               catalog.directory.parent in path.parents]
    if not parents:
        return firmware
    deepest = max(parents, key=lambda catalog: len(catalog.directory.parts))
    return deepest.default


def argument_spans(tokens, opening):
    depth = 0
    begin = opening + 1
    spans = []
    for index in range(begin, len(tokens)):
        value = tokens[index].group()
        if value in ("(", "[", "{"):
            depth += 1
        elif value in (")", "]", "}"):
            if value == ")" and depth == 0:
                spans.append((begin, index))
                return spans
            depth -= 1
        elif value == "," and depth == 0:
            spans.append((begin, index))
            begin = index + 1
    return []


def string_groups(tokens, begin, end):
    index = begin
    while index < end:
        if tokens[index].lastgroup != "string":
            index += 1
            continue
        next_index = index + 1
        while next_index < end and tokens[next_index].lastgroup == "string":
            next_index += 1
        value = "".join(decode_c_string(token.group()) for token in tokens[index:next_index])
        yield tokens[index].start(), value
        index = next_index


def source_files():
    # The installed firmware and its standard SD-card apps. Development
    # examples and standalone test programs are outside the menu catalog.
    for name in (
        "applications/main",
        "applications/settings",
        "applications/services",
        "applications/system",
        "applications/drivers",
        "applications/examples/example_locale",
        "lib/toolbox/settings_helpers",
    ):
        yield from (ROOT / name).rglob("*.c")


def check_source(path, resources, errors):
    source = path.read_text(encoding="utf-8")
    for key in re.findall(r"\bL10N(?:_RESOURCE|_REF)?\((\w+)\)", source):
        if key not in resources:
            errors.append(f"{path.relative_to(ROOT)}: unknown locale resource {key}")

    tokens = [token for token in TOKENS.finditer(source) if token.lastgroup != "skip"]
    reported = set()
    for index, token in enumerate(tokens[:-1]):
        function = token.group()
        if function not in UI_TEXT_ARGUMENTS or tokens[index + 1].group() != "(":
            continue
        args = argument_spans(tokens, index + 1)
        for text_arg in UI_TEXT_ARGUMENTS[function]:
            if text_arg >= len(args):
                continue
            for position, value in string_groups(tokens, *args[text_arg]):
                # Empty structural strings and formatting-only templates are
                # independent of the current language.
                if not value.strip() or not re.sub(FORMAT, "", value).strip():
                    continue
                if position in reported:
                    continue
                reported.add(position)
                line = source.count("\n", 0, position) + 1
                errors.append(
                    f"{path.relative_to(ROOT)}:{line}: literal UI text in {function}: {value!r}"
                )


def main():
    errors = []
    catalogs, firmware = collect_catalogs(errors)
    if errors and not catalogs:
        print("\n".join(errors), file=sys.stderr)
        return 1
    glyphs = read_bdf(ROOT / "assets/fonts/Zpix.bdf")
    extra_missing = {}
    for catalog in catalogs:
        for tag, language in catalog.languages.items():
            for key, value in language.messages.items():
                missing = {character for character in value if ord(character) >= 128 and ord(character) not in glyphs}
                if not missing:
                    continue
                if tag in (DEFAULT_LANGUAGE, CHINESE):
                    errors.append(f"{catalog.directory}/{tag}/{key}: characters missing from Zpix: {''.join(sorted(missing))}")
                else:
                    extra_missing.setdefault(tag, set()).update(missing)
    for path in source_files():
        check_source(path, resources_for(path, catalogs, firmware), errors)
    for tag, missing in sorted(extra_missing.items()):
        print(f"{tag}: {len(missing)} characters need an optional fallback font.")
    if errors:
        print("\n".join(errors), file=sys.stderr)
        print(f"{len(errors)} localization issue(s)", file=sys.stderr)
        return 1
    print(f"Checked {len(firmware)} firmware resources and {len(catalogs)} independent catalogs, formatting, glyph coverage and direct UI calls.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
