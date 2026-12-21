#include "multi_converter_mode_select.h"

#include <gui/elements.h>

static MultiConverterUnitType adjacent_destination(
    const MultiConverterModeSelect* selection, int direction) {
    const MultiConverterUnit* origin = &multi_converter_get_unit(selection->selected_unit_type_orig);
    for(int i = 1; i < MULTI_CONVERTER_AVAILABLE_UNITS; i++) {
        MultiConverterUnitType unit = multi_converter_get_unit_type_offset(
            selection->selected_unit_type_dest, i * direction);
        if(unit != selection->selected_unit_type_orig && origin->allowed_function(unit)) {
            return unit;
        }
    }
    return selection->selected_unit_type_dest;
}

static void draw_unit(
    Canvas* canvas, FuriString* label, int x, int baseline, MultiConverterUnitType unit, bool selected) {
    canvas_set_color(canvas, ColorBlack);
    if(selected) {
        canvas_draw_box(canvas, x - 2, baseline - 10, 55, 12);
        canvas_set_color(canvas, ColorWhite);
    }
    furi_string_set(label, locale_resource_text(multi_converter_get_unit(unit).name));
    elements_scrollable_text_line(canvas, x, baseline, 51, label, ELEMENTS_TEXT_SCROLL_AUTO, false);
    canvas_set_color(canvas, ColorBlack);
}

void multi_converter_mode_select_draw(
    Canvas* const canvas,
    const MultiConverterState* multi_converter_state) {
    const MultiConverterModeSelect* selection = &multi_converter_state->select;
    FuriString* label = furi_string_alloc();

    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 8, 10, L10N(From));
    canvas_draw_str(canvas, 72, 10, L10N(To));

    draw_unit(canvas, label, 8, 22, multi_converter_get_unit_type_offset(
                                      selection->selected_unit_type_orig, -1), false);
    draw_unit(canvas, label, 8, 34, selection->selected_unit_type_orig, true);
    draw_unit(canvas, label, 8, 46, multi_converter_get_unit_type_offset(
                                      selection->selected_unit_type_orig, 1), false);

    draw_unit(canvas, label, 72, 22, adjacent_destination(selection, -1), false);
    draw_unit(canvas, label, 72, 34, selection->selected_unit_type_dest, true);
    draw_unit(canvas, label, 72, 46, adjacent_destination(selection, 1), false);
    canvas_draw_glyph(canvas, selection->select_orig ? 1 : 65, 34, '>');

    canvas_draw_box(canvas, 0, 52, 128, 12);
    canvas_set_color(canvas, ColorWhite);
    furi_string_set(label, L10N(Apply));
    elements_scrollable_text_line(canvas, 3, 62, 59, label, ELEMENTS_TEXT_SCROLL_AUTO, false);
    furi_string_set(label, L10N(Cancel));
    elements_scrollable_text_line(canvas, 66, 62, 59, label, ELEMENTS_TEXT_SCROLL_AUTO, false);
    canvas_set_color(canvas, ColorBlack);
    furi_string_free(label);
}

void multi_converter_mode_select_reset(MultiConverterState* const multi_converter_state) {
    // initial pre-selected values are equal to the current selected values
    (multi_converter_state->select).selected_unit_type_orig =
        multi_converter_state->unit_type_orig;
    (multi_converter_state->select).selected_unit_type_dest =
        multi_converter_state->unit_type_dest;

    (multi_converter_state->select).select_orig = 1;
}

MultiConverterModeTrigger multi_converter_mode_select_exit(
    uint8_t save_changes,
    MultiConverterState* const multi_converter_state) {
    if(save_changes) {
        multi_converter_state->unit_type_dest =
            (multi_converter_state->select).selected_unit_type_dest;

        if(multi_converter_state->unit_type_orig ==
           (multi_converter_state->select).selected_unit_type_orig) {
            // if the ORIGIN unit didn't changed, just trigger the convert

            return Convert;
        } else {
            multi_converter_state->unit_type_orig =
                (multi_converter_state->select).selected_unit_type_orig;
            multi_converter_state->unit_type_dest =
                (multi_converter_state->select).selected_unit_type_dest;

            return Reset;
        }
    }

    return None;
}

void multi_converter_mode_select_switch(MultiConverterState* const multi_converter_state) {
    (multi_converter_state->select).select_orig ^= 1;
}

void multi_converter_mode_select_change_unit(
    int8_t direction,
    MultiConverterState* const multi_converter_state) {
    MultiConverterUnitType d;
    if((multi_converter_state->select).select_orig) {
        (multi_converter_state->select).selected_unit_type_orig =
            multi_converter_get_unit_type_offset(
                (multi_converter_state->select).selected_unit_type_orig, direction);
        d = (multi_converter_state->select).selected_unit_type_dest;
    } else {
        d = multi_converter_get_unit_type_offset(
            multi_converter_state->select.selected_unit_type_dest, direction);
    }

    // check each unit with the ORIGIN allowed_function() to make sure we're selecting a valid DESTINATION
    // (when changing the ORIGIN unit the DIRECTION in which we'll switch the DESTINATION will be the SAME);
    // also notice that ORIGIN must be DIFFERENT than DESTINATION
    int i = 0;
    while(i < MULTI_CONVERTER_AVAILABLE_UNITS) {
        if(multi_converter_available_units[(multi_converter_state->select).selected_unit_type_orig]
               .allowed_function(d) &&
           (multi_converter_state->select).selected_unit_type_orig != d) {
            (multi_converter_state->select).selected_unit_type_dest = d;
            break;
        }

        d = multi_converter_get_unit_type_offset(d, direction);
        i++;
    }
}
