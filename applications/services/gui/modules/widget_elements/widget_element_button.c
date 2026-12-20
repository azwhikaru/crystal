#include "widget_element_i.h"
#include "../localized_text_i.h"
#include <gui/elements.h>

typedef struct {
    GuiButtonType button_type;
    GuiLocalizedText text;
    ButtonCallback callback;
    void* context;
} GuiButtonModel;

static void gui_button_draw(Canvas* canvas, WidgetElement* element) {
    furi_assert(canvas);
    furi_assert(element);
    GuiButtonModel* model = element->model;

    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontSecondary);

    if(model->button_type == GuiButtonTypeLeft) {
        elements_button_left(canvas, gui_localized_text_get(&model->text));
    } else if(model->button_type == GuiButtonTypeRight) {
        elements_button_right(canvas, gui_localized_text_get(&model->text));
    } else if(model->button_type == GuiButtonTypeCenter) {
        elements_button_center(canvas, gui_localized_text_get(&model->text));
    }
}

static bool gui_button_input(InputEvent* event, WidgetElement* element) {
    GuiButtonModel* model = element->model;
    bool consumed = false;

    if(model->callback == NULL) return consumed;

    if((model->button_type == GuiButtonTypeLeft) && (event->key == InputKeyLeft)) {
        model->callback(model->button_type, event->type, model->context);
        consumed = true;
    } else if((model->button_type == GuiButtonTypeRight) && (event->key == InputKeyRight)) {
        model->callback(model->button_type, event->type, model->context);
        consumed = true;
    } else if((model->button_type == GuiButtonTypeCenter) && (event->key == InputKeyOk)) {
        model->callback(model->button_type, event->type, model->context);
        consumed = true;
    }

    return consumed;
}

static void gui_button_free(WidgetElement* gui_button) {
    furi_assert(gui_button);

    GuiButtonModel* model = gui_button->model;
    gui_localized_text_clear(&model->text);
    free(gui_button->model);
    free(gui_button);
}

static WidgetElement* widget_element_button_create_impl(
    GuiButtonType button_type,
    const char* text,
    LocaleResource resource,
    ButtonCallback callback,
    void* context) {
    // Allocate and init model
    GuiButtonModel* model = malloc(sizeof(GuiButtonModel));
    model->button_type = button_type;
    model->callback = callback;
    model->context = context;
    model->text = (GuiLocalizedText){0};
    if(text)
        gui_localized_text_set(&model->text, text);
    else
        gui_localized_text_set_ref(&model->text, resource);

    // Allocate and init Element
    WidgetElement* gui_button = malloc(sizeof(WidgetElement));
    gui_button->parent = NULL;
    gui_button->input = gui_button_input;
    gui_button->draw = gui_button_draw;
    gui_button->free = gui_button_free;
    gui_button->model = model;

    return gui_button;
}

WidgetElement* widget_element_button_create(
    GuiButtonType button_type,
    const char* text,
    ButtonCallback callback,
    void* context) {
    return widget_element_button_create_impl(
        button_type, text, (LocaleResource){0}, callback, context);
}

WidgetElement* widget_element_button_create_ref(
    GuiButtonType button_type,
    LocaleResource text,
    ButtonCallback callback,
    void* context) {
    return widget_element_button_create_impl(button_type, NULL, text, callback, context);
} //-V773
