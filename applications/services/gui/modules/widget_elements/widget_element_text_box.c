#include "widget_element_i.h"
#include "../localized_text_i.h"
#include <gui/elements.h>

typedef struct {
    uint8_t x;
    uint8_t y;
    uint8_t width;
    uint8_t height;
    Align horizontal;
    Align vertical;
    GuiLocalizedText text;
    bool strip_to_dots;
} GuiTextBoxModel;

static void gui_text_box_draw(Canvas* canvas, WidgetElement* element) {
    furi_assert(canvas);
    furi_assert(element);
    GuiTextBoxModel* model = element->model;

    const char* text = gui_localized_text_get(&model->text);
    if(*text) {
        elements_text_box(
            canvas,
            model->x,
            model->y,
            model->width,
            model->height,
            model->horizontal,
            model->vertical,
            text,
            model->strip_to_dots);
    }
}

static void gui_text_box_free(WidgetElement* gui_string) {
    furi_assert(gui_string);

    GuiTextBoxModel* model = gui_string->model;
    gui_localized_text_clear(&model->text);
    free(gui_string->model);
    free(gui_string);
}

static WidgetElement* widget_element_text_box_create_impl(
    uint8_t x,
    uint8_t y,
    uint8_t width,
    uint8_t height,
    Align horizontal,
    Align vertical,
    const char* text,
    LocaleResource resource,
    bool strip_to_dots) {
    furi_assert(text || locale_resource_valid(resource));

    // Allocate and init model
    GuiTextBoxModel* model = malloc(sizeof(GuiTextBoxModel));
    model->x = x;
    model->y = y;
    model->width = width;
    model->height = height;
    model->horizontal = horizontal;
    model->vertical = vertical;
    model->text = (GuiLocalizedText){0};
    if(text)
        gui_localized_text_set(&model->text, text);
    else
        gui_localized_text_set_ref(&model->text, resource);
    model->strip_to_dots = strip_to_dots;

    // Allocate and init Element
    WidgetElement* gui_string = malloc(sizeof(WidgetElement));
    gui_string->parent = NULL;
    gui_string->input = NULL;
    gui_string->draw = gui_text_box_draw;
    gui_string->free = gui_text_box_free;
    gui_string->model = model;

    return gui_string;
}

WidgetElement* widget_element_text_box_create(
    uint8_t x,
    uint8_t y,
    uint8_t width,
    uint8_t height,
    Align horizontal,
    Align vertical,
    const char* text,
    bool strip_to_dots) {
    return widget_element_text_box_create_impl(
        x, y, width, height, horizontal, vertical, text, (LocaleResource){0}, strip_to_dots);
}

WidgetElement* widget_element_text_box_create_ref(
    uint8_t x,
    uint8_t y,
    uint8_t width,
    uint8_t height,
    Align horizontal,
    Align vertical,
    LocaleResource text,
    bool strip_to_dots) {
    return widget_element_text_box_create_impl(
        x, y, width, height, horizontal, vertical, NULL, text, strip_to_dots);
} //-V773

void widget_element_text_box_set_text(WidgetElement* gui_string, const char* text) {
    GuiTextBoxModel* model = gui_string->model;
    gui_localized_text_set(&model->text, text);
}
