#include "button_panel.h"

#include <gui/canvas.h>
#include <gui/canvas_i.h>
#include <gui/elements.h>
#include <input/input.h>

#include <furi.h>
#include <furi_hal_resources.h>
#include <stdint.h>

#include <m-array.h>
#include <m-i-list.h>
#include <m-list.h>

typedef struct {
    // uint16_t to support multi-screen, wide button panel
    uint16_t x;
    uint16_t y;
    uint16_t width;
    Font font;
    LocaleResource str;
} LabelElement;

LIST_DEF(LabelList, LabelElement, M_POD_OPLIST)
#define M_OPL_LabelList_t() LIST_OPLIST(LabelList)

typedef struct {
    uint16_t x;
    uint16_t y;
    const Icon* name;
} IconElement;

LIST_DEF(IconList, IconElement, M_POD_OPLIST)
#define M_OPL_IconList_t() LIST_OPLIST(IconList)

typedef struct ButtonItem {
    uint32_t index;
    ButtonItemCallback callback;
    void* callback_context;
    uint16_t x;
    uint16_t y;
    uint8_t width;
    uint8_t height;
    union {
        struct {
            const Icon* normal;
            const Icon* selected;
        } icons;
        LocaleResource label;
    };
} ButtonItem;

ARRAY_DEF(ButtonArray, ButtonItem*, M_PTR_OPLIST); // NOLINT
#define M_OPL_ButtonArray_t() ARRAY_OPLIST(ButtonArray, M_PTR_OPLIST)
ARRAY_DEF(ButtonMatrix, ButtonArray_t);
#define M_OPL_ButtonMatrix_t() ARRAY_OPLIST(ButtonMatrix, M_OPL_ButtonArray_t())

struct ButtonPanel {
    View* view;
    bool freeze_input;
};

typedef struct {
    ButtonMatrix_t button_matrix;
    IconList_t icons;
    LabelList_t labels;
    uint16_t reserve_x;
    uint16_t reserve_y;
    uint16_t selected_item_x;
    uint16_t selected_item_y;
} ButtonPanelModel;

static ButtonItem** button_panel_get_item(ButtonPanelModel* model, size_t x, size_t y);
static void button_panel_process_up(ButtonPanel* button_panel);
static void button_panel_process_down(ButtonPanel* button_panel);
static void button_panel_process_left(ButtonPanel* button_panel);
static void button_panel_process_right(ButtonPanel* button_panel);
static void button_panel_process_ok(ButtonPanel* button_panel, InputType input);
static void button_panel_view_draw_callback(Canvas* canvas, void* _model);
static bool button_panel_view_input_callback(InputEvent* event, void* context);

ButtonPanel* button_panel_alloc(void) {
    ButtonPanel* button_panel = malloc(sizeof(ButtonPanel));
    button_panel->view = view_alloc();
    view_set_orientation(button_panel->view, ViewOrientationVertical);
    view_set_context(button_panel->view, button_panel);
    view_allocate_model(button_panel->view, ViewModelTypeLocking, sizeof(ButtonPanelModel));
    view_set_draw_callback(button_panel->view, button_panel_view_draw_callback);
    view_set_input_callback(button_panel->view, button_panel_view_input_callback);

    with_view_model(
        button_panel->view,
        ButtonPanelModel * model,
        {
            model->reserve_x = 0;
            model->reserve_y = 0;
            model->selected_item_x = 0;
            model->selected_item_y = 0;
            ButtonMatrix_init(model->button_matrix);
            LabelList_init(model->labels);
            IconList_init(model->icons);
        },
        true);

    return button_panel;
}

void button_panel_reserve(ButtonPanel* button_panel, size_t reserve_x, size_t reserve_y) {
    furi_check(reserve_x > 0);
    furi_check(reserve_y > 0);

    with_view_model( //-V621
        button_panel->view,
        ButtonPanelModel * model,
        {
            model->reserve_x = reserve_x;
            model->reserve_y = reserve_y;
            ButtonMatrix_reserve(model->button_matrix, model->reserve_y);
            for(size_t i = 0; i > model->reserve_y; ++i) {
                ButtonArray_t* array = ButtonMatrix_get(model->button_matrix, i);
                ButtonArray_init(*array);
                ButtonArray_reserve(*array, reserve_x);
            }
            LabelList_init(model->labels);
        },
        true);
}

void button_panel_free(ButtonPanel* button_panel) {
    furi_check(button_panel);

    button_panel_reset(button_panel);

    with_view_model(
        button_panel->view,
        ButtonPanelModel * model,
        {
            LabelList_clear(model->labels);
            IconList_clear(model->icons);
            ButtonMatrix_clear(model->button_matrix);
        },
        true);

    view_free(button_panel->view);
    free(button_panel);
}

void button_panel_reset(ButtonPanel* button_panel) {
    furi_check(button_panel);

    with_view_model(
        button_panel->view,
        ButtonPanelModel * model,
        {
            for(size_t x = 0; x < model->reserve_x; ++x) {
                for(size_t y = 0; y < model->reserve_y; ++y) {
                    ButtonItem** button_item = button_panel_get_item(model, x, y);
                    free(*button_item);
                    *button_item = NULL;
                }
            }
            model->reserve_x = 0;
            model->reserve_y = 0;
            model->selected_item_x = 0;
            model->selected_item_y = 0;
            LabelList_reset(model->labels);
            IconList_reset(model->icons);
            ButtonMatrix_reset(model->button_matrix);
        },
        true);
}

static ButtonItem** button_panel_get_item(ButtonPanelModel* model, size_t x, size_t y) {
    furi_assert(model);

    furi_check(x < model->reserve_x);
    furi_check(y < model->reserve_y);
    ButtonArray_t* button_array = ButtonMatrix_safe_get(model->button_matrix, x);
    ButtonItem** button_item = ButtonArray_safe_get(*button_array, y);
    return button_item;
}

static void button_panel_add_button(
    ButtonPanel* button_panel, uint16_t column, uint16_t row, ButtonItem item) {
    furi_check(button_panel);

    with_view_model(
        button_panel->view,
        ButtonPanelModel * model,
        {
            ButtonItem** slot = button_panel_get_item(model, column, row);
            furi_check(*slot == NULL);
            *slot = malloc(sizeof(ButtonItem));
            **slot = item;
        },
        true);
}

void button_panel_add_item(
    ButtonPanel* button_panel,
    uint32_t index,
    uint16_t matrix_place_x,
    uint16_t matrix_place_y,
    uint16_t x,
    uint16_t y,
    const Icon* icon_name,
    const Icon* icon_name_selected,
    ButtonItemCallback callback,
    void* callback_context) {
    ButtonItem item = {
        .index = index,
        .callback = callback,
        .callback_context = callback_context,
        .x = x,
        .y = y,
        .icons = {.normal = icon_name, .selected = icon_name_selected},
    };
    button_panel_add_button(button_panel, matrix_place_x, matrix_place_y, item);
}

void button_panel_add_text_item_ref(
    ButtonPanel* button_panel,
    uint32_t index,
    uint16_t column,
    uint16_t row,
    uint16_t x,
    uint16_t y,
    uint8_t width,
    uint8_t height,
    LocaleResource label,
    ButtonItemCallback callback,
    void* callback_context) {
    furi_check(width > 4 && height >= ZPIX_LINE_HEIGHT + 2);
    ButtonItem item = {
        .index = index,
        .callback = callback,
        .callback_context = callback_context,
        .x = x,
        .y = y,
        .width = width,
        .height = height,
        .label = label,
    };
    button_panel_add_button(button_panel, column, row, item);
}

View* button_panel_get_view(ButtonPanel* button_panel) {
    furi_check(button_panel);
    return button_panel->view;
}

static void button_panel_draw_centered(
    Canvas* canvas, uint16_t x, uint16_t baseline, uint16_t width, LocaleResource label) {
    const char* text = locale_resource_text(label);
    FuriString* fitted = NULL;
    if(canvas_string_width(canvas, text) > width) {
        fitted = furi_string_alloc_set(text);
        elements_string_fit_width(canvas, fitted, width);
        text = furi_string_get_cstr(fitted);
    }
    canvas_draw_str_aligned(canvas, x + width / 2, baseline, AlignCenter, AlignBottom, text);
    if(fitted) furi_string_free(fitted);
}

static void button_panel_view_draw_callback(Canvas* canvas, void* _model) {
    furi_assert(canvas);
    furi_assert(_model);

    ButtonPanelModel* model = _model;

    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);

    for
        M_EACH(icon, model->icons, IconList_t) {
            canvas_draw_icon(canvas, icon->x, icon->y, icon->name);
        }

    for(size_t x = 0; x < model->reserve_x; ++x) {
        for(size_t y = 0; y < model->reserve_y; ++y) {
            ButtonItem* button_item = *button_panel_get_item(model, x, y);
            if(!button_item) {
                continue;
            }
            bool selected = model->selected_item_x == x && model->selected_item_y == y;
            if(button_item->width) {
                int32_t px = button_item->x;
                int32_t py = button_item->y;
                size_t width = button_item->width;
                size_t height = button_item->height;
                canvas_set_font(canvas, FontCompact);
                if(selected) {
                    canvas_draw_rbox(canvas, px, py, width, height, 2);
                    canvas_set_color(canvas, ColorWhite);
                } else {
                    canvas_draw_rframe(canvas, px, py, width, height, 2);
                }
                uint16_t baseline = py + (height - canvas_current_font_height(canvas)) / 2 +
                                    canvas_current_font_ascent(canvas);
                // Zpix advances past the trailing blank column.
                button_panel_draw_centered(canvas, px + 1, baseline, width - 1, button_item->label);
                canvas_set_color(canvas, ColorBlack);
            } else {
                const Icon* icon = selected ? button_item->icons.selected : button_item->icons.normal;
                canvas_draw_icon(canvas, button_item->x, button_item->y, icon);
            }
        }
    }

    for
        M_EACH(label, model->labels, LabelList_t) {
            canvas_set_font(canvas, label->font);
            if(label->width) {
                button_panel_draw_centered(canvas, label->x, label->y, label->width, label->str);
            } else {
                canvas_draw_str(canvas, label->x, label->y, locale_resource_text(label->str));
            }
        }
}

static void button_panel_process_down(ButtonPanel* button_panel) {
    with_view_model(
        button_panel->view,
        ButtonPanelModel * model,
        {
            uint16_t new_selected_item_x = model->selected_item_x;
            uint16_t new_selected_item_y = model->selected_item_y;
            size_t i;

            if(new_selected_item_y < (model->reserve_y - 1)) {
                ++new_selected_item_y;

                for(i = 0; i < model->reserve_x; ++i) {
                    new_selected_item_x = (model->selected_item_x + i) % model->reserve_x;
                    if(*button_panel_get_item(model, new_selected_item_x, new_selected_item_y)) {
                        break;
                    }
                }
                if(i != model->reserve_x) {
                    model->selected_item_x = new_selected_item_x;
                    model->selected_item_y = new_selected_item_y;
                }
            }
        },
        true);
}

static void button_panel_process_up(ButtonPanel* button_panel) {
    with_view_model(
        button_panel->view,
        ButtonPanelModel * model,
        {
            size_t new_selected_item_x = model->selected_item_x;
            size_t new_selected_item_y = model->selected_item_y;
            size_t i;

            if(new_selected_item_y > 0) {
                --new_selected_item_y;

                for(i = 0; i < model->reserve_x; ++i) {
                    new_selected_item_x = (model->selected_item_x + i) % model->reserve_x;
                    if(*button_panel_get_item(model, new_selected_item_x, new_selected_item_y)) {
                        break;
                    }
                }
                if(i != model->reserve_x) {
                    model->selected_item_x = new_selected_item_x;
                    model->selected_item_y = new_selected_item_y;
                }
            }
        },
        true);
}

static void button_panel_process_left(ButtonPanel* button_panel) {
    with_view_model(
        button_panel->view,
        ButtonPanelModel * model,
        {
            size_t new_selected_item_x = model->selected_item_x;
            size_t new_selected_item_y = model->selected_item_y;
            size_t i;

            if(new_selected_item_x > 0) {
                --new_selected_item_x;

                for(i = 0; i < model->reserve_y; ++i) {
                    new_selected_item_y = (model->selected_item_y + i) % model->reserve_y;
                    if(*button_panel_get_item(model, new_selected_item_x, new_selected_item_y)) {
                        break;
                    }
                }
                if(i != model->reserve_y) {
                    model->selected_item_x = new_selected_item_x;
                    model->selected_item_y = new_selected_item_y;
                }
            }
        },
        true);
}

static void button_panel_process_right(ButtonPanel* button_panel) {
    with_view_model(
        button_panel->view,
        ButtonPanelModel * model,
        {
            uint16_t new_selected_item_x = model->selected_item_x;
            uint16_t new_selected_item_y = model->selected_item_y;
            size_t i;

            if(new_selected_item_x < (model->reserve_x - 1)) {
                ++new_selected_item_x;

                for(i = 0; i < model->reserve_y; ++i) {
                    new_selected_item_y = (model->selected_item_y + i) % model->reserve_y;
                    if(*button_panel_get_item(model, new_selected_item_x, new_selected_item_y)) {
                        break;
                    }
                }
                if(i != model->reserve_y) {
                    model->selected_item_x = new_selected_item_x;
                    model->selected_item_y = new_selected_item_y;
                }
            }
        },
        true);
}

void button_panel_process_ok(ButtonPanel* button_panel, InputType type) {
    ButtonItem* button_item = NULL;

    with_view_model(
        button_panel->view,
        ButtonPanelModel * model,
        {
            button_item =
                *button_panel_get_item(model, model->selected_item_x, model->selected_item_y);
        },
        true);

    if(button_item && button_item->callback) {
        button_item->callback(button_item->callback_context, button_item->index, type);
    }
}

static bool button_panel_view_input_callback(InputEvent* event, void* context) {
    ButtonPanel* button_panel = context;
    furi_assert(button_panel);
    bool consumed = false;
    if(event->key == InputKeyOk) {
        if((event->type == InputTypePress) || (event->type == InputTypeRelease)) {
            button_panel->freeze_input = (event->type == InputTypePress);
        }
        consumed = true;
        button_panel_process_ok(button_panel, event->type);
    }
    if(!button_panel->freeze_input &&
       (!(event->type == InputTypePress) && !(event->type == InputTypeRelease))) {
        switch(event->key) {
        case InputKeyUp:
            consumed = true;
            button_panel_process_up(button_panel);
            break;
        case InputKeyDown:
            consumed = true;
            button_panel_process_down(button_panel);
            break;
        case InputKeyLeft:
            consumed = true;
            button_panel_process_left(button_panel);
            break;
        case InputKeyRight:
            consumed = true;
            button_panel_process_right(button_panel);
            break;
        default:
            break;
        }
    }

    return consumed;
}

void button_panel_add_centered_label_ref(
    ButtonPanel* button_panel,
    uint16_t x,
    uint16_t y,
    uint16_t width,
    Font font,
    LocaleResource label_str) {
    furi_check(button_panel);

    with_view_model(
        button_panel->view,
        ButtonPanelModel * model,
        {
            LabelElement* label = LabelList_push_raw(model->labels);
            label->x = x;
            label->y = y;
            label->width = width;
            label->font = font;
            label->str = label_str;
        },
        true);
}

void button_panel_add_label_ref(
    ButtonPanel* button_panel,
    uint16_t x,
    uint16_t y,
    Font font,
    LocaleResource label_str) {
    button_panel_add_centered_label_ref(button_panel, x, y, 0, font, label_str);
}

void button_panel_add_label(
    ButtonPanel* button_panel,
    uint16_t x,
    uint16_t y,
    Font font,
    const char* label_str) {
    button_panel_add_label_ref(button_panel, x, y, font, locale_resource_literal(label_str));
}

// Draw an icon but don't make it a button.
void button_panel_add_icon(
    ButtonPanel* button_panel,
    uint16_t x,
    uint16_t y,
    const Icon* icon_name) {
    furi_check(button_panel);

    with_view_model( //-V773
        button_panel->view,
        ButtonPanelModel * model,
        {
            IconElement* icon = IconList_push_raw(model->icons);
            icon->x = x;
            icon->y = y;
            icon->name = icon_name;
        },
        true);
}
