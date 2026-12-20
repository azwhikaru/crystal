#include "dialog_ex.h"
#include "localized_text_i.h"
#include <gui/elements_i.h>
#include <furi.h>

struct DialogEx {
    View* view;
    void* context;
    DialogExResultCallback callback;
    bool enable_extended_events;
};

typedef struct {
    GuiLocalizedText text;
    uint8_t x;
    uint8_t y;
    Align horizontal;
    Align vertical;
} TextElement;

typedef struct {
    int8_t x;
    int8_t y;
    const Icon* icon;
} IconElement;

typedef struct {
    TextElement header;
    TextElement text;
    IconElement icon;
    Font header_font;
    Font body_font;

    GuiLocalizedText left_text;
    GuiLocalizedText center_text;
    GuiLocalizedText right_text;
} DialogExModel;

static void dialog_ex_draw_button(
    Canvas* canvas, void (*draw)(Canvas*, const char*), const char* text, size_t width) {
    if(!*text) return;
    if(canvas_string_width(canvas, text) <= width) {
        draw(canvas, text);
    } else {
        FuriString* label = furi_string_alloc_set_str(text);
        elements_string_fit_width(canvas, label, width);
        draw(canvas, furi_string_get_cstr(label));
        furi_string_free(label);
    }
}

static void dialog_ex_draw_buttons(Canvas* canvas, const DialogExModel* model) {
    const char* left = gui_localized_text_get(&model->left_text);
    const char* center = gui_localized_text_get(&model->center_text);
    const char* right = gui_localized_text_get(&model->right_text);
    const int32_t width = canvas_width(canvas);
    // The element button extents include their icons, padding and tapered edges.
    const int32_t side_margin = 16;
    const int32_t center_margin = 18;
    const int32_t gap = 2;
    int32_t side_width = width;
    int32_t center_width = width;
    if(*center && (*left || *right)) {
        center_width = MIN(width, canvas_string_width(canvas, center) + center_margin);
        const int32_t side_needed = MAX(
            canvas_string_width(canvas, left), canvas_string_width(canvas, right)) + side_margin;
        if(side_needed + gap > (width - center_width) / 2) {
            center_width = MIN(center_width, width / 3);
        }
        side_width = (width - center_width) / 2 - gap;
    } else if(*left && *right) {
        side_width = (width - gap) / 2;
    }
    dialog_ex_draw_button(canvas, elements_button_left, left, MAX(0, side_width - side_margin));
    dialog_ex_draw_button(
        canvas, elements_button_center, center, MAX(0, center_width - center_margin));
    dialog_ex_draw_button(canvas, elements_button_right, right, MAX(0, side_width - side_margin));
}

static void dialog_ex_view_draw_callback(Canvas* canvas, void* _model) {
    DialogExModel* model = _model;

    // Prepare canvas
    canvas_set_color(canvas, ColorBlack);

    if(model->icon.icon != NULL) {
        canvas_draw_icon(canvas, model->icon.x, model->icon.y, model->icon.icon);
    }

    canvas_set_font(canvas, model->body_font);
    const bool has_buttons = *gui_localized_text_get(&model->left_text) ||
                             *gui_localized_text_get(&model->center_text) ||
                             *gui_localized_text_get(&model->right_text);
    int32_t bottom = canvas_height(canvas);
    if(has_buttons) bottom -= MAX(12u, canvas_current_font_height(canvas) + 1) + 1;

    canvas_set_font(canvas, model->header_font);
    const char* header = gui_localized_text_get(&model->header.text);
    if(*header) {
        elements_multiline_text_bounded(
            canvas,
            model->header.x,
            model->header.y,
            model->header.horizontal,
            model->header.vertical,
            bottom,
            header);
    }

    // Draw text
    canvas_set_font(canvas, model->body_font);
    const char* body = gui_localized_text_get(&model->text.text);
    if(*body) {
        elements_multiline_text_bounded(
            canvas,
            model->text.x,
            model->text.y,
            model->text.horizontal,
            model->text.vertical,
            bottom,
            body);
    }

    dialog_ex_draw_buttons(canvas, model);
}

static bool dialog_ex_view_input_callback(InputEvent* event, void* context) {
    DialogEx* dialog_ex = context;
    bool consumed = false;
    bool left_text_present = false;
    bool center_text_present = false;
    bool right_text_present = false;

    with_view_model(
        dialog_ex->view,
        DialogExModel * model,
        {
            left_text_present = *gui_localized_text_get(&model->left_text);
            center_text_present = *gui_localized_text_get(&model->center_text);
            right_text_present = *gui_localized_text_get(&model->right_text);
        },
        false);

    if(dialog_ex->callback) {
        if(event->type == InputTypeShort) {
            if(event->key == InputKeyLeft && left_text_present) {
                dialog_ex->callback(DialogExResultLeft, dialog_ex->context);
                consumed = true;
            } else if(event->key == InputKeyOk && center_text_present) {
                dialog_ex->callback(DialogExResultCenter, dialog_ex->context);
                consumed = true;
            } else if(event->key == InputKeyRight && right_text_present) {
                dialog_ex->callback(DialogExResultRight, dialog_ex->context);
                consumed = true;
            }
        }

        if(event->type == InputTypePress && dialog_ex->enable_extended_events) {
            if(event->key == InputKeyLeft && left_text_present) {
                dialog_ex->callback(DialogExPressLeft, dialog_ex->context);
                consumed = true;
            } else if(event->key == InputKeyOk && center_text_present) {
                dialog_ex->callback(DialogExPressCenter, dialog_ex->context);
                consumed = true;
            } else if(event->key == InputKeyRight && right_text_present) {
                dialog_ex->callback(DialogExPressRight, dialog_ex->context);
                consumed = true;
            }
        }

        if(event->type == InputTypeRelease && dialog_ex->enable_extended_events) {
            if(event->key == InputKeyLeft && left_text_present) {
                dialog_ex->callback(DialogExReleaseLeft, dialog_ex->context);
                consumed = true;
            } else if(event->key == InputKeyOk && center_text_present) {
                dialog_ex->callback(DialogExReleaseCenter, dialog_ex->context);
                consumed = true;
            } else if(event->key == InputKeyRight && right_text_present) {
                dialog_ex->callback(DialogExReleaseRight, dialog_ex->context);
                consumed = true;
            }
        }
    }

    return consumed;
}

DialogEx* dialog_ex_alloc(void) {
    DialogEx* dialog_ex = malloc(sizeof(DialogEx));
    dialog_ex->view = view_alloc();
    view_set_context(dialog_ex->view, dialog_ex);
    view_allocate_model(dialog_ex->view, ViewModelTypeLocking, sizeof(DialogExModel));
    view_set_draw_callback(dialog_ex->view, dialog_ex_view_draw_callback);
    view_set_input_callback(dialog_ex->view, dialog_ex_view_input_callback);
    with_view_model(
        dialog_ex->view,
        DialogExModel * model,
        {
            model->header.text = (GuiLocalizedText){0};
            model->header.x = 0;
            model->header.y = 0;
            model->header.horizontal = AlignLeft;
            model->header.vertical = AlignBottom;

            model->text.text = (GuiLocalizedText){0};
            model->text.x = 0;
            model->text.y = 0;
            model->text.horizontal = AlignLeft;
            model->text.vertical = AlignBottom;

            model->icon.x = 0;
            model->icon.y = 0;
            model->icon.icon = NULL;
            model->header_font = FontPrimary;
            model->body_font = FontSecondary;

            model->left_text = (GuiLocalizedText){0};
            model->center_text = (GuiLocalizedText){0};
            model->right_text = (GuiLocalizedText){0};
        },
        false);
    dialog_ex->enable_extended_events = false;
    return dialog_ex;
}

void dialog_ex_free(DialogEx* dialog_ex) {
    furi_check(dialog_ex);
    with_view_model(
        dialog_ex->view,
        DialogExModel * model,
        {
            gui_localized_text_clear(&model->header.text);
            gui_localized_text_clear(&model->text.text);
            gui_localized_text_clear(&model->left_text);
            gui_localized_text_clear(&model->center_text);
            gui_localized_text_clear(&model->right_text);
        },
        false);
    view_free(dialog_ex->view);
    free(dialog_ex);
}

View* dialog_ex_get_view(DialogEx* dialog_ex) {
    furi_check(dialog_ex);
    return dialog_ex->view;
}

void dialog_ex_set_result_callback(DialogEx* dialog_ex, DialogExResultCallback callback) {
    furi_check(dialog_ex);
    dialog_ex->callback = callback;
}

void dialog_ex_set_context(DialogEx* dialog_ex, void* context) {
    furi_check(dialog_ex);
    dialog_ex->context = context;
}

void dialog_ex_set_text_fonts(DialogEx* dialog_ex, Font header, Font body) {
    furi_check(dialog_ex);
    with_view_model(
        dialog_ex->view,
        DialogExModel * model,
        {
            model->header_font = header;
            model->body_font = body;
        },
        true);
}

void dialog_ex_set_header(
    DialogEx* dialog_ex,
    const char* text,
    uint8_t x,
    uint8_t y,
    Align horizontal,
    Align vertical) {
    furi_check(dialog_ex);
    with_view_model(
        dialog_ex->view,
        DialogExModel * model,
        {
            gui_localized_text_set(&model->header.text, text);
            model->header.x = x;
            model->header.y = y;
            model->header.horizontal = horizontal;
            model->header.vertical = vertical;
        },
        true);
}

void dialog_ex_set_header_ref(
    DialogEx* dialog_ex,
    LocaleResource text,
    uint8_t x,
    uint8_t y,
    Align horizontal,
    Align vertical) {
    furi_check(dialog_ex);
    with_view_model(
        dialog_ex->view,
        DialogExModel * model,
        {
            gui_localized_text_set_ref(&model->header.text, text);
            model->header.x = x;
            model->header.y = y;
            model->header.horizontal = horizontal;
            model->header.vertical = vertical;
        },
        true);
}

void dialog_ex_set_text(
    DialogEx* dialog_ex,
    const char* text,
    uint8_t x,
    uint8_t y,
    Align horizontal,
    Align vertical) {
    furi_check(dialog_ex);
    with_view_model(
        dialog_ex->view,
        DialogExModel * model,
        {
            gui_localized_text_set(&model->text.text, text);
            model->text.x = x;
            model->text.y = y;
            model->text.horizontal = horizontal;
            model->text.vertical = vertical;
        },
        true);
}

void dialog_ex_set_text_ref(
    DialogEx* dialog_ex,
    LocaleResource text,
    uint8_t x,
    uint8_t y,
    Align horizontal,
    Align vertical) {
    furi_check(dialog_ex);
    with_view_model(
        dialog_ex->view,
        DialogExModel * model,
        {
            gui_localized_text_set_ref(&model->text.text, text);
            model->text.x = x;
            model->text.y = y;
            model->text.horizontal = horizontal;
            model->text.vertical = vertical;
        },
        true);
}

void dialog_ex_set_icon(DialogEx* dialog_ex, uint8_t x, uint8_t y, const Icon* icon) {
    furi_check(dialog_ex);
    with_view_model(
        dialog_ex->view,
        DialogExModel * model,
        {
            model->icon.x = x;
            model->icon.y = y;
            model->icon.icon = icon;
        },
        true);
}

void dialog_ex_set_left_button_text(DialogEx* dialog_ex, const char* text) {
    furi_check(dialog_ex);
    with_view_model(
        dialog_ex->view,
        DialogExModel * model,
        { gui_localized_text_set(&model->left_text, text); },
        true);
}

void dialog_ex_set_left_button_text_ref(DialogEx* dialog_ex, LocaleResource text) {
    furi_check(dialog_ex);
    with_view_model(
        dialog_ex->view,
        DialogExModel * model,
        { gui_localized_text_set_ref(&model->left_text, text); },
        true);
}

void dialog_ex_set_center_button_text(DialogEx* dialog_ex, const char* text) {
    furi_check(dialog_ex);
    with_view_model(
        dialog_ex->view,
        DialogExModel * model,
        { gui_localized_text_set(&model->center_text, text); },
        true);
}

void dialog_ex_set_center_button_text_ref(DialogEx* dialog_ex, LocaleResource text) {
    furi_check(dialog_ex);
    with_view_model(
        dialog_ex->view,
        DialogExModel * model,
        { gui_localized_text_set_ref(&model->center_text, text); },
        true);
}

void dialog_ex_set_right_button_text(DialogEx* dialog_ex, const char* text) {
    furi_check(dialog_ex);
    with_view_model(
        dialog_ex->view,
        DialogExModel * model,
        { gui_localized_text_set(&model->right_text, text); },
        true);
}

void dialog_ex_set_right_button_text_ref(DialogEx* dialog_ex, LocaleResource text) {
    furi_check(dialog_ex);
    with_view_model(
        dialog_ex->view,
        DialogExModel * model,
        { gui_localized_text_set_ref(&model->right_text, text); },
        true);
}

void dialog_ex_reset(DialogEx* dialog_ex) {
    furi_check(dialog_ex);
    with_view_model(
        dialog_ex->view,
        DialogExModel * model,
        {
            model->icon.icon = NULL;
            model->header_font = FontPrimary;
            model->body_font = FontSecondary;
            gui_localized_text_clear(&model->header.text);
            gui_localized_text_clear(&model->text.text);

            gui_localized_text_clear(&model->left_text);
            gui_localized_text_clear(&model->center_text);
            gui_localized_text_clear(&model->right_text);
        },
        true);
    dialog_ex->context = NULL;
    dialog_ex->callback = NULL;
}

void dialog_ex_enable_extended_events(DialogEx* dialog_ex) {
    furi_check(dialog_ex);
    dialog_ex->enable_extended_events = true;
}

void dialog_ex_disable_extended_events(DialogEx* dialog_ex) {
    furi_check(dialog_ex);
    dialog_ex->enable_extended_events = false;
}
