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
    bool paginate;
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
            model->paginate);
    }
}

bool widget_element_text_box_draw_bounded(Canvas* canvas, WidgetElement* element, int32_t bottom) {
    furi_assert(canvas);
    furi_assert(element);
    if(element->draw != gui_text_box_draw) return false;
    GuiTextBoxModel* model = element->model;

    const char* text = gui_localized_text_get(&model->text);
    if(*text) {
        size_t height = model->height;
        bool paginate = model->paginate;
        if(model->y < bottom && model->y + (int32_t)height > bottom) {
            height = (size_t)(bottom - model->y);
            paginate = true;
        }
        elements_text_box(
            canvas,
            model->x,
            model->y,
            model->width,
            height,
            model->horizontal,
            model->vertical,
            text,
            paginate);
    }
    return true;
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
    bool paginate) {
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
    model->paginate = paginate;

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
    bool paginate) {
    return widget_element_text_box_create_impl(
        x, y, width, height, horizontal, vertical, text, (LocaleResource){0}, paginate);
}

WidgetElement* widget_element_text_box_create_ref(
    uint8_t x,
    uint8_t y,
    uint8_t width,
    uint8_t height,
    Align horizontal,
    Align vertical,
    LocaleResource text,
    bool paginate) {
    return widget_element_text_box_create_impl(
        x, y, width, height, horizontal, vertical, NULL, text, paginate);
} //-V773

void widget_element_text_box_set_text(WidgetElement* gui_string, const char* text) {
    GuiTextBoxModel* model = gui_string->model;
    gui_localized_text_set(&model->text, text);
}
