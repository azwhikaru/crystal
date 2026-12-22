#include "widget_element_i.h"
#include <gui/elements_i.h>
#include <m-array.h>
#include <toolbox/utf8.h>

#define WIDGET_ELEMENT_TEXT_SCROLL_BAR_OFFSET (4)

typedef struct {
    Font font;
    Align horizontal;
    FuriString* text;
} TextScrollLineArray;

ARRAY_DEF(TextScrollLineArray, TextScrollLineArray, M_POD_OPLIST) //-V658

typedef struct {
    TextScrollLineArray_t line_array;
    uint8_t x;
    uint8_t y;
    uint8_t width;
    uint8_t height;
    uint8_t layout_height;
    FuriString* text;
    LocaleResource resource;
    uint32_t generation;
    uint16_t scroll_pos_total;
    uint16_t scroll_pos_current;
    bool text_formatted;
} WidgetElementTextScrollModel;

static bool
    widget_element_text_scroll_process_ctrl_symbols(TextScrollLineArray* line, FuriString* text) {
    bool processed = false;

    do {
        if(furi_string_size(text) < 2 || furi_string_get_char(text, 0) != '\e') break;
        char ctrl_symbol = furi_string_get_char(text, 1);
        if(ctrl_symbol == 'c') {
            line->horizontal = AlignCenter;
        } else if(ctrl_symbol == 'r') {
            line->horizontal = AlignRight;
        } else if(ctrl_symbol == '#') {
            line->font = FontPrimary;
        } else if(ctrl_symbol == '*') {
            line->font = FontKeyboard;
        }
        furi_string_right(text, 2);
        processed = true;
    } while(false);

    return processed;
}

void widget_element_text_scroll_add_line(WidgetElement* element, TextScrollLineArray* line) {
    WidgetElementTextScrollModel* model = element->model;
    TextScrollLineArray new_line;
    new_line.font = line->font;
    new_line.horizontal = line->horizontal;
    new_line.text = furi_string_alloc_set(line->text);
    TextScrollLineArray_push_back(model->line_array, new_line);
}

static void widget_element_text_scroll_update_total(
    Canvas* canvas,
    WidgetElementTextScrollModel* model,
    uint8_t eff_height) {
    // Find the last page using the same glyph height and descent as the draw callback.
    size_t first = TextScrollLineArray_size(model->line_array);
    size_t height = 0;
    while(first > 0) {
        TextScrollLineArray* line = TextScrollLineArray_get(model->line_array, first - 1);
        const CanvasFontParameters* params = canvas_get_font_params(canvas, line->font);
        height = MAX(
            height ? height + params->leading_default : 0,
            (size_t)(params->height + params->descender));
        if(height > eff_height) break;
        first--;
    }
    model->scroll_pos_total = MAX(1u, MIN(first + 1, TextScrollLineArray_size(model->line_array)));
    if(model->scroll_pos_current >= model->scroll_pos_total) {
        model->scroll_pos_current = model->scroll_pos_total - 1;
    }
    model->layout_height = eff_height;
}

static void widget_element_text_scroll_fill_lines(
    Canvas* canvas,
    WidgetElement* element,
    uint8_t eff_height) {
    WidgetElementTextScrollModel* model = element->model;
    const uint8_t draw_x = (model->x == 0) ? 2 : model->x;
    const int32_t max_w = (int32_t)canvas_width(canvas) - (int32_t)draw_x -
                          WIDGET_ELEMENT_TEXT_SCROLL_BAR_OFFSET - 1;
    if(max_w > 0 && model->width > (uint8_t)max_w) {
        model->width = (uint8_t)max_w;
    }
    TextScrollLineArray line_tmp;
    bool all_text_processed = false;
    line_tmp.text = furi_string_alloc();
    bool reached_new_line = true;

    while(!all_text_processed) {
        if(reached_new_line) {
            // Set default line properties
            line_tmp.font = FontSecondary;
            line_tmp.horizontal = AlignLeft;
            // Process control symbols
            while(widget_element_text_scroll_process_ctrl_symbols(&line_tmp, model->text))
                ;
        }
        // Set canvas font
        canvas_set_font(canvas, line_tmp.font);

        const char* start = furi_string_get_cstr(model->text);
        const char* end;
        const char* next = elements_wrap_line(canvas, start, model->width, &end);
        furi_string_reset(line_tmp.text);
        for(const char* cursor = start; cursor < end;) {
            uint32_t codepoint = utf8_next(&cursor);
            furi_string_utf8_push(
                line_tmp.text,
                codepoint == UTF8_INVALID_CODEPOINT ? UTF8_REPLACEMENT_CHARACTER : codepoint);
        }
        widget_element_text_scroll_add_line(element, &line_tmp);
        reached_new_line = next > start && next[-1] == '\n';
        if(!reached_new_line && *next == '\n') {
            next++;
            reached_new_line = true;
        }
        all_text_processed = !*next && !reached_new_line;
        furi_string_right(model->text, next - start);
    }

    furi_string_free(line_tmp.text);

    widget_element_text_scroll_update_total(canvas, model, eff_height);
}

static void widget_element_text_scroll_clear_lines(WidgetElementTextScrollModel* model) {
    TextScrollLineArray_it_t it;
    for(TextScrollLineArray_it(it, model->line_array); !TextScrollLineArray_end_p(it);
        TextScrollLineArray_next(it)) {
        furi_string_free(TextScrollLineArray_ref(it)->text);
    }
    TextScrollLineArray_reset(model->line_array);
    model->scroll_pos_current = 0;
    model->scroll_pos_total = 1;
}

static void widget_element_text_scroll_draw_impl(
    Canvas* canvas,
    WidgetElement* element,
    int32_t bottom) {
    furi_assert(canvas);
    furi_assert(element);

    furi_mutex_acquire(element->model_mutex, FuriWaitForever);

    WidgetElementTextScrollModel* model = element->model;
    const int32_t canvas_h = (int32_t)canvas_height(canvas);
    if(model->y >= canvas_h) {
        furi_mutex_release(element->model_mutex);
        return;
    }
    int32_t eff_h = model->height;
    if(model->y + eff_h > canvas_h) eff_h = canvas_h - model->y;
    if(model->y + eff_h >= canvas_h && eff_h > 12) eff_h -= 1;
    if(model->y < bottom && model->y + eff_h > bottom) eff_h = bottom - model->y;
    const uint8_t bounded_height = eff_h > 0 ? (uint8_t)eff_h : 0;

    if(locale_resource_valid(model->resource) &&
       (!model->text_formatted || model->generation != locale_get_generation())) {
        widget_element_text_scroll_clear_lines(model);
        if(model->text) furi_string_free(model->text);
        model->generation = locale_get_generation();
        model->text = furi_string_alloc_set(locale_resource_text(model->resource));
        model->text_formatted = false;
    }
    if(!model->text_formatted) {
        widget_element_text_scroll_fill_lines(canvas, element, bounded_height);
        furi_string_free(model->text);
        model->text = NULL;
        model->text_formatted = true;
    } else if(model->layout_height != bounded_height) {
        widget_element_text_scroll_update_total(canvas, model, bounded_height);
    }

    const uint8_t draw_x = (model->x == 0) ? 2 : model->x;
    uint8_t y = model->y;
    uint8_t x = draw_x;
    uint16_t curr_line = 0;
    if(TextScrollLineArray_size(model->line_array)) {
        TextScrollLineArray_it_t it;
        for(TextScrollLineArray_it(it, model->line_array); !TextScrollLineArray_end_p(it);
            TextScrollLineArray_next(it), curr_line++) {
            if(curr_line < model->scroll_pos_current) continue;
            TextScrollLineArray* line = TextScrollLineArray_ref(it);
            const CanvasFontParameters* params = canvas_get_font_params(canvas, line->font);
            if(y + params->height + params->descender > model->y + bounded_height) break;
            canvas_set_font(canvas, line->font);
            if(line->horizontal == AlignLeft) {
                x = draw_x;
            } else if(line->horizontal == AlignCenter) {
                x = draw_x + model->width / 2;
            } else if(line->horizontal == AlignRight) {
                x = draw_x + model->width;
            }
            canvas_draw_str_aligned(
                canvas, x, y, line->horizontal, AlignTop, furi_string_get_cstr(line->text));
            y += params->leading_default;
        }
        // Draw scroll bar
        if(model->scroll_pos_total > 1) {
            elements_scrollbar_pos(
                canvas,
                draw_x + model->width + WIDGET_ELEMENT_TEXT_SCROLL_BAR_OFFSET,
                model->y,
                bounded_height,
                model->scroll_pos_current,
                model->scroll_pos_total);
        }
    }

    furi_mutex_release(element->model_mutex);
}

static void widget_element_text_scroll_draw(Canvas* canvas, WidgetElement* element) {
    widget_element_text_scroll_draw_impl(canvas, element, (int32_t)canvas_height(canvas));
}

bool widget_element_text_scroll_draw_bounded(
    Canvas* canvas,
    WidgetElement* element,
    int32_t bottom) {
    furi_assert(canvas);
    furi_assert(element);
    if(element->draw != widget_element_text_scroll_draw) return false;
    widget_element_text_scroll_draw_impl(canvas, element, bottom);
    return true;
}

static bool widget_element_text_scroll_input(InputEvent* event, WidgetElement* element) {
    furi_assert(event);
    furi_assert(element);

    furi_mutex_acquire(element->model_mutex, FuriWaitForever);

    WidgetElementTextScrollModel* model = element->model;
    bool consumed = false;

    if((event->type == InputTypeShort) || (event->type == InputTypeRepeat)) {
        if(event->key == InputKeyUp) {
            if(model->scroll_pos_current > 0) {
                model->scroll_pos_current--;
            }
            consumed = true;
        } else if(event->key == InputKeyDown) {
            if((model->scroll_pos_total > 1) &&
               (model->scroll_pos_current < model->scroll_pos_total - 1)) {
                model->scroll_pos_current++;
            }
            consumed = true;
        }
    }

    furi_mutex_release(element->model_mutex);

    return consumed;
}

static void widget_element_text_scroll_free(WidgetElement* text_scroll) {
    furi_assert(text_scroll);

    WidgetElementTextScrollModel* model = text_scroll->model;
    widget_element_text_scroll_clear_lines(model);
    TextScrollLineArray_clear(model->line_array);
    if(model->text) furi_string_free(model->text);
    free(text_scroll->model);
    furi_mutex_free(text_scroll->model_mutex);
    free(text_scroll);
}

static WidgetElement* widget_element_text_scroll_create_impl(
    uint8_t x,
    uint8_t y,
    uint8_t width,
    uint8_t height,
    const char* text,
    LocaleResource resource) {
    furi_assert(text || locale_resource_valid(resource));

    // Allocate and init model
    WidgetElementTextScrollModel* model = malloc(sizeof(WidgetElementTextScrollModel));
    model->x = x;
    model->y = y;
    model->width = width - WIDGET_ELEMENT_TEXT_SCROLL_BAR_OFFSET;
    model->height = height;
    model->layout_height = 0;
    model->scroll_pos_current = 0;
    model->scroll_pos_total = 1;
    TextScrollLineArray_init(model->line_array);
    model->resource = resource;
    model->generation = 0;
    model->text_formatted = false;
    model->text = text ? furi_string_alloc_set(text) : NULL;

    WidgetElement* text_scroll = malloc(sizeof(WidgetElement));
    text_scroll->parent = NULL;
    text_scroll->draw = widget_element_text_scroll_draw;
    text_scroll->input = widget_element_text_scroll_input;
    text_scroll->free = widget_element_text_scroll_free;
    text_scroll->model = model;
    text_scroll->model_mutex = furi_mutex_alloc(FuriMutexTypeNormal);

    return text_scroll;
}

WidgetElement* widget_element_text_scroll_create(
    uint8_t x,
    uint8_t y,
    uint8_t width,
    uint8_t height,
    const char* text) {
    return widget_element_text_scroll_create_impl(x, y, width, height, text, (LocaleResource){0});
}

WidgetElement* widget_element_text_scroll_create_ref(
    uint8_t x,
    uint8_t y,
    uint8_t width,
    uint8_t height,
    LocaleResource text) {
    return widget_element_text_scroll_create_impl(x, y, width, height, NULL, text);
} //-V773
