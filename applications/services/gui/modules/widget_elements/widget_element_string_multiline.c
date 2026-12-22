#include "widget_element_i.h"
#include "../localized_text_i.h"
#include <gui/elements_i.h>

typedef struct {
    uint8_t x;
    uint8_t y;
    Align horizontal;
    Align vertical;
    Font font;
    GuiLocalizedText text;
} GuiStringMultiLineModel;

static void gui_string_multiline_draw(Canvas* canvas, WidgetElement* element) {
    furi_assert(canvas);
    furi_assert(element);
    GuiStringMultiLineModel* model = element->model;

    const char* text = gui_localized_text_get(&model->text);
    if(*text) {
        canvas_set_font(canvas, model->font);
        elements_multiline_text_aligned(
            canvas, model->x, model->y, model->horizontal, model->vertical, text);
    }
}

bool widget_element_string_multiline_draw_bounded(
    Canvas* canvas,
    WidgetElement* element,
    int32_t bottom) {
    furi_assert(canvas);
    furi_assert(element);
    if(element->draw != gui_string_multiline_draw) return false;
    GuiStringMultiLineModel* model = element->model;

    const char* text = gui_localized_text_get(&model->text);
    if(*text) {
        const int32_t limit = (model->y < bottom) ? bottom : (int32_t)canvas_height(canvas);
        canvas_set_font(canvas, model->font);
        elements_multiline_text_bounded(
            canvas, model->x, model->y, model->horizontal, model->vertical, limit, text);
    }
    return true;
}

static void gui_string_multiline_free(WidgetElement* gui_string) {
    furi_assert(gui_string);

    GuiStringMultiLineModel* model = gui_string->model;
    gui_localized_text_clear(&model->text);
    free(gui_string->model);
    free(gui_string);
}

static WidgetElement* widget_element_string_multiline_create_impl(
    uint8_t x,
    uint8_t y,
    Align horizontal,
    Align vertical,
    Font font,
    const char* text,
    LocaleResource resource) {
    furi_assert(text || locale_resource_valid(resource));

    // Allocate and init model
    GuiStringMultiLineModel* model = malloc(sizeof(GuiStringMultiLineModel));
    model->x = x;
    model->y = y;
    model->horizontal = horizontal;
    model->vertical = vertical;
    model->font = font;
    model->text = (GuiLocalizedText){0};
    if(text)
        gui_localized_text_set(&model->text, text);
    else
        gui_localized_text_set_ref(&model->text, resource);

    // Allocate and init Element
    WidgetElement* gui_string = malloc(sizeof(WidgetElement));
    gui_string->parent = NULL;
    gui_string->input = NULL;
    gui_string->draw = gui_string_multiline_draw;
    gui_string->free = gui_string_multiline_free;
    gui_string->model = model;

    return gui_string;
}

WidgetElement* widget_element_string_multiline_create(
    uint8_t x,
    uint8_t y,
    Align horizontal,
    Align vertical,
    Font font,
    const char* text) {
    return widget_element_string_multiline_create_impl(
        x, y, horizontal, vertical, font, text, (LocaleResource){0});
}

WidgetElement* widget_element_string_multiline_create_ref(
    uint8_t x,
    uint8_t y,
    Align horizontal,
    Align vertical,
    Font font,
    LocaleResource text) {
    return widget_element_string_multiline_create_impl(
        x, y, horizontal, vertical, font, NULL, text);
} //-V773
