#!/usr/bin/env python3
"""Validate locale catalogs and audit literal text that reaches known UI APIs."""

import re
import sys
from collections import defaultdict
from pathlib import Path

from generate_unicode_font import read_bdf
from locale_resources import (
    CHINESE,
    C_STRING,
    DEFAULT_LANGUAGE,
    FORMAT as LOCALE_FORMAT,
    decode_c_string,
    discover_catalogs,
    format_signature,
    merge_catalogs,
    read_catalog,
)

ROOT = Path(__file__).resolve().parents[1]
CATALOG = ROOT / "applications"
NATIVE_SOURCE_SUFFIXES = {".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx"}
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
    "text_box_set_text_ref": (1,),
    "widget_add_string_element": (6,),
    "widget_add_string_multiline_element": (6,),
    "widget_add_text_box_element": (7,),
    "widget_add_text_scroll_element": (5,),
    "widget_element_text_box_set_text": (1,),
    "widget_add_button_element": (2,),
    "elements_multiline_text_aligned": (5,),
    "elements_multiline_text_bounded": (6,),
    "elements_draw_fitted_text": (6,),
    "elements_draw_scroll_text": (5,),
    "elements_button_bounded": (1,),
    "elements_bubble_str": (3,),
    "elements_scrollable_text_line": (4,),
    "elements_scrollable_text_line_centered": (4,),
    "elements_multiline_text": (3,),
    "elements_multiline_text_framed": (3,),
    "elements_text_box": (7,),
    "elements_progress_bar_with_text": (5,),
    "elements_button_left": (1,),
    "elements_button_right": (1,),
    "elements_button_top_left": (1,),
    "elements_button_top_right": (1,),
    "clock_draw_button": (4,),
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
UI_TEXT_ARGUMENTS["button_panel_add_centered_label_ref"] = (5,)
UI_TEXT_ARGUMENTS["button_panel_add_text_item_ref"] = (8,)


# Text assembled by these writers may subsequently be passed to a GUI call.
BORROWING_UI_APIS = {
    "byte_input_set_header_text": (1,),
    "text_input_set_header_text": (1,),
    "menu_add_item": (1,),
    "button_menu_add_item": (1,),
    "button_menu_set_header": (1,),
    "button_panel_add_label": (4,),
    "popup_set_header": (1,),
    "popup_set_text": (1,),
    "text_box_set_text": (1,),
    "dialog_message_set_header": (1,),
    "dialog_message_set_text": (1,),
    "dialog_message_set_buttons": (1, 2, 3),
    "dialog_message_show_storage_error": (1,),
}
TEMPORARY_LOCALE_TEXT = {
    "L10N",
    "locale_resource_text",
    "locale_resource_lookup",
    "storage_error_get_text",
}

TEXT_WRITERS = {
    "snprintf": 2,
    "sprintf": 1,
    "strcpy": 1,
    "strncpy": 1,
    "strlcpy": 1,
    "strcat": 1,
    "strlcat": 1,
    "furi_string_printf": 1,
    "furi_string_cat_printf": 1,
    "furi_string_set": 1,
    "furi_string_set_str": 1,
    "furi_string_cat": 1,
    "furi_string_cat_str": 1,
}
IDENTIFIER = r"[A-Za-z_]\w*"
TEXT_NAME = re.compile(
    rf"(?:furi_string_get_cstr\()?&?({IDENTIFIER}(?:(?:->|\.){IDENTIFIER})*)"
    r"(?:\[[^\[\]]*\])?\)?$"
)
TEXT_DECLARATION = re.compile(
    rf"(?:(?:static|const|volatile)\s+)*(?:char|FuriString)\b\s*(?:\*\s*(?:const\s+)?)?"
    rf"({IDENTIFIER})(?:\s*\[[^\[\]]*\])?\s*$"
)
INDIRECT_WORD = re.compile(r"[A-Za-z]{2,}|" + HAN)

# The protocol selection table contains model names with their frequencies.
# The other two literals are the short Momentum brand and a CLI status.
PROTOCOL_SOURCE = Path("applications/main/subghz/scenes/subghz_scene_set_type.c")
VERBATIM = {
    (Path("applications/services/gui/modules/menu.c"), "name", "MNTM"),
    (Path("applications/services/loader/loader.c"), "error_message", "App started"),
}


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
        # Explicit, reviewed language-independent data can remain a constant
        # (for example a protocol identifier or a fixed file name).
        if not (
            index >= 2 and tokens[index - 2].group() == "L10N_VERBATIM"
            and tokens[index - 1].group() == "("
            and next_index < len(tokens) and tokens[next_index].group() == ")"
        ):
            value = "".join(decode_c_string(token.group()) for token in tokens[index:next_index])
            yield tokens[index].start(), value
        index = next_index


def native_sources(directory):
    return (
        path for path in sorted(directory.rglob("*"))
        if path.suffix.lower() in NATIVE_SOURCE_SUFFIXES and path.is_file()
    )


def source_files(catalogs):
    # Check firmware UI and enforce the same checks for adapted bundled apps.
    # audit_release_locales.py inventories every shipped app, including ones
    # with no catalog yet.
    for name in (
        "applications/main",
        "applications/settings",
        "applications/services",
        "applications/system",
        "applications/drivers",
        "applications/debug/battery_test_app",
        "applications/examples/example_locale",
        "lib/toolbox/settings_helpers",
    ):
        yield from (ROOT / name).rglob("*.c")

    external = CATALOG / "external"
    adapted = (
        catalog.directory.parent for catalog in catalogs
        if catalog.scope == "app" and catalog.directory.is_relative_to(external)
    )
    yield from sorted({path for directory in adapted for path in native_sources(directory)})


def text_name(tokens, span):
    expression = "".join(token.group() for token in tokens[slice(*span)])
    match = TEXT_NAME.fullmatch(expression)
    return match[1] if match else None


def assignment_value(source, tokens, index):
    # Assignments and initialized char buffers, pointers, and string tables.
    start = index - 1
    while start >= 0 and tokens[start].group() not in (";", "{", "}", ",", "(", ")", ":"):
        start -= 1
    start += 1
    target = text_name(tokens, (start, index))
    if not target:
        declaration = source[tokens[start].start():tokens[index].start()].strip()
        match = TEXT_DECLARATION.fullmatch(declaration)
        if not match:
            return None, None
        target = match[1]

    depth = 0
    for end in range(index + 1, len(tokens)):
        token = tokens[end].group()
        if token in ("(", "[", "{"):
            depth += 1
        elif token in (")", "]", "}"):
            if not depth:
                return target, (index + 1, end)
            depth -= 1
        elif not depth and token in (";", ","):
            return target, (index + 1, end)
    return None, None


def indirect_literal(path, name, value):
    if (path, name, value) in VERBATIM:
        return False
    if path == PROTOCOL_SOURCE and name == "submenu_names" and value.lower().endswith("mhz"):
        return False
    # Hex strings, layout delimiters and numeric templates do not carry prose.
    visible = STYLE.sub("", re.sub(FORMAT, "", value)).strip()
    return bool(INDIRECT_WORD.search(visible))




def _find_ui_wrappers(tokens):
    """Detect single-file helper functions that forward a const char* param to a UI sink."""
    wrappers = {}
    skip_names = {"if", "for", "while", "switch", "return", "sizeof", "alignof"}
    n = len(tokens)
    i = 0
    while i < n:
        if (
            tokens[i].lastgroup == "id"
            and tokens[i].group() not in UI_TEXT_ARGUMENTS
            and tokens[i].group() not in skip_names
            and i + 1 < n
            and tokens[i + 1].group() == "("
        ):
            # Look backward briefly to confirm this is a function definition (has a return type token, not a call).
            prev = tokens[i - 1].group() if i > 0 else ""
            if prev and prev not in (";", "{", "}", ",", "=", "(", "?", ":", "&&", "||", "!"):
                # Match parameter list
                depth = 1
                j = i + 2
                while j < n and depth > 0:
                    g = tokens[j].group()
                    if g == "(":
                        depth += 1
                    elif g == ")":
                        depth -= 1
                    j += 1
                if j < n and tokens[j].group() == "{":
                    # Parse parameter list for const char* <name>
                    param_tokens = tokens[i + 2 : j - 1]
                    params = []
                    cur = []
                    pd = 0
                    for tok in param_tokens:
                        g = tok.group()
                        if g in ("(", "[", "{"):
                            pd += 1
                            cur.append(tok)
                        elif g in (")", "]", "}"):
                            pd -= 1
                            cur.append(tok)
                        elif g == "," and pd == 0:
                            params.append(cur)
                            cur = []
                        else:
                            cur.append(tok)
                    if cur:
                        params.append(cur)
                    str_params = {}
                    for pidx, pt in enumerate(params):
                        names = [t.group() for t in pt]
                        # Match: const char * <ident>  (and not double pointer / array)
                        if "const" in names and "char" in names and "*" in names and names.count("*") == 1:
                            star_i = names.index("*")
                            if star_i + 1 < len(names) and pt[star_i + 1].lastgroup == "id":
                                pname = names[star_i + 1]
                                if star_i + 2 == len(names):
                                    str_params[pname] = pidx
                    if str_params:
                        # Find matching body closing brace
                        bd = 1
                        k = j + 1
                        while k < n and bd > 0:
                            g = tokens[k].group()
                            if g == "{":
                                bd += 1
                            elif g == "}":
                                bd -= 1
                            k += 1
                        body_end = k - 1
                        # Inspect calls inside body
                        fname = tokens[i].group()
                        for m in range(j + 1, body_end - 1):
                            callee = tokens[m].group()
                            if callee in UI_TEXT_ARGUMENTS and tokens[m + 1].group() == "(":
                                cargs = argument_spans(tokens, m + 1)
                                for ai in UI_TEXT_ARGUMENTS[callee]:
                                    if ai < len(cargs):
                                        aname = text_name(tokens, cargs[ai])
                                        if aname in str_params:
                                            wrappers.setdefault(fname, set()).add(str_params[aname])
                        i = k
                        continue
        i += 1
    return wrappers

def check_source(path, resources, errors, layout=None):
    source = path.read_text(encoding="utf-8")
    relative = path.relative_to(ROOT)
    for key in re.findall(r"\bL10N(?:_RESOURCE|_REF)?\((\w+)\)", source):
        if key not in resources:
            errors.append(f"{relative}: unknown locale resource {key}")

    tokens = [token for token in TOKENS.finditer(source) if token.lastgroup != "skip"]
    if layout is not None:
        layout.record_source(path, source, tokens, UI_TEXT_ARGUMENTS)
    literals = defaultdict(list)
    aliases = defaultdict(set)
    displayed = {}
    reported = set()

    def report(position, function, value):
        if position not in reported:
            line = source.count("\n", 0, position) + 1
            errors.append(f"{relative}:{line}: literal UI text in {function}: {value!r}")
            reported.add(position)

    def record_assignment(name, span):
        literals[name].extend(string_groups(tokens, *span))
        alias = text_name(tokens, span)
        if alias and alias != name:
            aliases[name].add(alias)

    for index, token in enumerate(tokens[:-1]):
        function = token.group()
        following = tokens[index + 1].group()
        if function == "=" and (
            index > 0 and following != "=" and tokens[index - 1].group() not in ("=", "!", "<", ">")
        ):
            name, span = assignment_value(source, tokens, index)
            if name:
                record_assignment(name, span)

        if following != "(" or (function not in UI_TEXT_ARGUMENTS and function not in TEXT_WRITERS):
            continue
        args = argument_spans(tokens, index + 1)
        for arg in UI_TEXT_ARGUMENTS.get(function, ()):
            if arg >= len(args):
                continue
            for position, value in string_groups(tokens, *args[arg]):
                if re.sub(FORMAT, "", value).strip():
                    report(position, function, value)
            name = text_name(tokens, args[arg])
            if name:
                displayed.setdefault(name, function)
            if function in BORROWING_UI_APIS and arg in BORROWING_UI_APIS[function]:
                arg_tokens = tokens[slice(*args[arg])]
                for pos, tok in enumerate(arg_tokens[:-1]):
                    callee = tok.group()
                    if callee in TEMPORARY_LOCALE_TEXT and arg_tokens[pos + 1].group() == "(":
                        line = source.count("\n", 0, tok.start()) + 1
                        errors.append(
                            f"{relative}:{line}: temporary {callee}() passed to non-copying "
                            f"{function}(); use *_ref or copy first"
                        )
        writer_arg = TEXT_WRITERS.get(function)
        if writer_arg is not None and writer_arg < len(args):
            name = text_name(tokens, args[0])
            if name:
                for span in args[writer_arg:]:
                    record_assignment(name, span)

    wrappers = _find_ui_wrappers(tokens)
    if wrappers:
        for index, token in enumerate(tokens[:-1]):
            wname = token.group()
            if wname not in wrappers or tokens[index + 1].group() != "(":
                continue
            prev = tokens[index - 1].group() if index > 0 else ""
            # Skip the function definition itself
            if prev and prev not in (";", "{", "}", ",", "=", "(", "?", ":", "&&", "||", "!"):
                # Still allow `return wrapper(...)`
                if prev != "return":
                    continue
            args = argument_spans(tokens, index + 1)
            for pidx in sorted(wrappers[wname]):
                if pidx < len(args):
                    for position, value in string_groups(tokens, *args[pidx]):
                        if indirect_literal(relative, wname, value):
                            report(position, f"{wname}()", value)

    pending = list(displayed.items())
    for name, function in pending:
        for alias in sorted(aliases[name]):
            if alias not in displayed:
                displayed[alias] = function
                pending.append((alias, function))
        for position, value in literals[name]:
            if indirect_literal(relative, name, value):
                report(position, function, value)



def check_animation_captions(glyphs, errors):
    desktop = read_catalog(CATALOG / "services/desktop/locales")
    assets = ROOT / "assets"
    paths = [
        *(assets / "dolphin").glob("*/*/meta.txt"),
        *(assets / "packs").glob("*/Anims/*/meta.txt"),
    ]
    for path in sorted(paths):
        # The lab screen displays intentionally scrambled characters.
        if path.parent.name == "L3_Lab_research_128x54":
            continue
        for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
            if not line.startswith("Text: "):
                continue
            prefix = "Text: @i18n:"
            key = line.removeprefix(prefix)
            where = f"{path.relative_to(ROOT)}:{number}"
            if key not in desktop.default or format_signature(desktop.default[key]):
                errors.append(f"{where}: use a plain desktop locale resource for the caption")
                continue
            for tag in (DEFAULT_LANGUAGE, CHINESE):
                text = desktop.languages[tag].messages.get(key)
                if not text:
                    errors.append(f"{where}: missing {tag} caption {key}")
                    continue
                lines = text.splitlines()
                # Allow room for the bubble padding and the tail on either side.
                widths = [sum(glyphs[ord(char)][1] for char in line if ord(char) in glyphs)
                          for line in lines]
                if len(lines) > 5 or max(widths, default=0) > 116:
                    errors.append(f"{where}: {tag}/{key} exceeds the desktop bubble bounds")


def check_infrared_assets(errors):
    app = ROOT / "applications/main/infrared"
    # The old label images are still shipped as SDK icons. The remote's UI
    # should use locale resources so a new translation never needs artwork.
    legacy = re.compile(
        r"\bI_(?:[a-z_]+_text|cool|heat|max|red|green|blue|white)(?:_hover)?_\d+x\d+\b"
    )
    for path in sorted((app / "scenes").glob("infrared_scene_universal_*.c")):
        for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
            if legacy.search(line):
                errors.append(f"{path.relative_to(ROOT)}:{number}: use a locale label for the IR control")

    source = (app / "scenes/infrared_scene_learn.c").read_text(encoding="utf-8")
    commands = {
        name.lower() for name in re.findall(r'\{\s*"([^"]+)",\s*L10N_REF\(InfraredKey\w+\)', source)
    }
    for path in sorted((app / "resources/infrared/assets").glob("*.ir")):
        data = path.read_text(encoding="utf-8")
        for name in set(re.findall(r"^name: (.+)$", data, re.M)):
            if name.lower() not in commands:
                errors.append(f"{path.relative_to(ROOT)}: missing label for IR command {name!r}")


def main():
    errors = []
    catalogs, firmware = collect_catalogs(errors)
    if errors and not catalogs:
        print("\n".join(errors), file=sys.stderr)
        return 1
    glyphs = read_bdf(ROOT / "assets/fonts/FusionPixel12.bdf")
    check_animation_captions(glyphs, errors)
    check_infrared_assets(errors)
    extra_missing = {}
    for catalog in catalogs:
        for tag, language in catalog.languages.items():
            for key, value in language.messages.items():
                missing = {character for character in value if ord(character) >= 128 and ord(character) not in glyphs}
                if not missing:
                    continue
                if tag in (DEFAULT_LANGUAGE, CHINESE):
                    errors.append(f"{catalog.directory}/{tag}/{key}: characters missing from FusionPixel12: {''.join(sorted(missing))}")
                else:
                    extra_missing.setdefault(tag, set()).update(missing)
    for path in source_files(catalogs):
        check_source(path, resources_for(path, catalogs, firmware), errors)
    for tag, missing in sorted(extra_missing.items()):
        print(f"{tag}: {len(missing)} characters need an optional fallback font.")
    if errors:
        print("\n".join(errors), file=sys.stderr)
        print(f"{len(errors)} localization issue(s)", file=sys.stderr)
        return 1
    print(f"Checked {len(firmware)} firmware resources and {len(catalogs)} independent catalogs, formatting, glyph coverage and UI text.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
