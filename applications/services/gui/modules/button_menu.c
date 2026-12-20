#include "button_menu.h"

#include <gui/canvas_i.h>
#include <gui/elements.h>
#include <input/input.h>

#include <furi.h>
#include <assets_icons.h>

#include <stdint.h>
#include <m-array.h>

#define SCROLL_INTERVAL    (333)
#define ITEM_FIRST_OFFSET  17
#define ITEM_NEXT_OFFSET   2
#define ITEM_HEIGHT        15
#define ITEM_WIDTH         64
#define BUTTONS_PER_SCREEN 6

struct ButtonMenuItem {
    LocaleResource label;
    int32_t index;
    ButtonMenuItemCallback callback;
    ButtonMenuItemType type;
    void* callback_context;
};

ARRAY_DEF(ButtonMenuItemArray, ButtonMenuItem, M_POD_OPLIST); //-V658

struct ButtonMenu {
    View* view;
    bool freeze_input;
};

typedef struct {
    ButtonMenuItemArray_t items;
    size_t position;
    LocaleResource header;
    size_t scroll_counter;
    FuriTimer* scroll_timer;
} ButtonMenuModel;

static void button_menu_draw_button(
    Canvas* canvas,
    uint8_t item_position,
    const ButtonMenuItem* item,
    bool selected,
    size_t scroll_counter) {
    const int32_t y = ITEM_FIRST_OFFSET + item_position * (ITEM_HEIGHT + ITEM_NEXT_OFFSET);
    canvas_set_color(canvas, ColorBlack);
    if(selected) {
        if(item->type == ButtonMenuItemTypeControl) {
            elements_slightly_rounded_box(canvas, 0, y, ITEM_WIDTH, ITEM_HEIGHT);
        } else {
            canvas_draw_rbox(canvas, 0, y, ITEM_WIDTH, ITEM_HEIGHT, 5);
        }
        canvas_set_color(canvas, ColorWhite);
    } else if(item->type != ButtonMenuItemTypeControl) {
        canvas_draw_rframe(canvas, 0, y, ITEM_WIDTH, ITEM_HEIGHT, 5);
    }

    FuriString* label = furi_string_alloc_set_str(locale_resource_text(item->label));
    const int32_t baseline = y + 2 + canvas_current_font_ascent(canvas);
    elements_scrollable_text_line_centered(
        canvas,
        ITEM_WIDTH / 2,
        baseline,
        ITEM_WIDTH - 8,
        label,
        selected ? scroll_counter : 0,
        !selected,
        true);
    furi_string_free(label);
}

static void button_menu_view_draw_callback(Canvas* canvas, void* _model) {
    furi_assert(canvas);
    furi_assert(_model);

    ButtonMenuModel* model = (ButtonMenuModel*)_model;
    canvas_set_font(canvas, FontCompact);

    const size_t active_screen = model->position / BUTTONS_PER_SCREEN;
    const size_t items_size = ButtonMenuItemArray_size(model->items);
    const size_t max_screen = items_size ? (items_size - 1) / BUTTONS_PER_SCREEN : 0;

    if(active_screen > 0) {
        canvas_draw_icon(canvas, 58, 4, &I_InfraredArrowUp_4x8);
    }

    if(max_screen > active_screen) {
        canvas_draw_icon(canvas, 30, 119, &I_InfraredArrowDown_4x8);
    }

    if(locale_resource_valid(model->header)) {
        FuriString* label = furi_string_alloc_set_str(locale_resource_text(model->header));
        const size_t width = max_screen > 0 ? 54 : 60;
        elements_scrollable_text_line_centered(
            canvas,
            width / 2 + 2,
            12,
            width,
            label,
            model->scroll_counter,
            false,
            true);
        furi_string_free(label);
    }

    size_t item_position = 0;
    ButtonMenuItemArray_it_t it;

    for(ButtonMenuItemArray_it(it, model->items); !ButtonMenuItemArray_end_p(it);
        ButtonMenuItemArray_next(it), ++item_position) {
        if(active_screen == (item_position / BUTTONS_PER_SCREEN)) {
            button_menu_draw_button(
                canvas,
                item_position % BUTTONS_PER_SCREEN,
                ButtonMenuItemArray_cref(it),
                item_position == model->position,
                model->scroll_counter);
        }
    }
}

static void button_menu_process_up(ButtonMenu* button_menu) {
    furi_assert(button_menu);

    with_view_model(
        button_menu->view,
        ButtonMenuModel * model,
        {
            if(model->position > 0) {
                model->position--;
                model->scroll_counter = 0;
            } else {
                model->position = ButtonMenuItemArray_size(model->items) - 1;
                model->scroll_counter = 0;
            }
        },
        true);
}

static void button_menu_process_down(ButtonMenu* button_menu) {
    furi_assert(button_menu);

    with_view_model(
        button_menu->view,
        ButtonMenuModel * model,
        {
            if(model->position < (ButtonMenuItemArray_size(model->items) - 1)) {
                model->position++;
                model->scroll_counter = 0;
            } else {
                model->position = 0;
                model->scroll_counter = 0;
            }
        },
        true);
}

static void button_menu_process_right(ButtonMenu* button_menu) {
    furi_assert(button_menu);

    with_view_model(
        button_menu->view,
        ButtonMenuModel * model,
        {
            if(ButtonMenuItemArray_size(model->items) > BUTTONS_PER_SCREEN) {
                size_t position_candidate = model->position + BUTTONS_PER_SCREEN;
                position_candidate -= position_candidate % BUTTONS_PER_SCREEN;
                if(position_candidate < (ButtonMenuItemArray_size(model->items))) {
                    model->position = position_candidate;
                    model->scroll_counter = 0;
                } else {
                    model->position = 0;
                    model->scroll_counter = 0;
                }
            }
        },
        true);
}

static void button_menu_process_left(ButtonMenu* button_menu) {
    furi_assert(button_menu);

    with_view_model(
        button_menu->view,
        ButtonMenuModel * model,
        {
            if(ButtonMenuItemArray_size(model->items) > BUTTONS_PER_SCREEN) {
                size_t position_candidate;
                if(model->position < BUTTONS_PER_SCREEN) {
                    position_candidate = (ButtonMenuItemArray_size(model->items) - 1);
                } else {
                    position_candidate = model->position - BUTTONS_PER_SCREEN;
                };
                position_candidate -= position_candidate % BUTTONS_PER_SCREEN;
                model->position = position_candidate;
                model->scroll_counter = 0;
            }
        },
        true);
}

static void button_menu_process_ok(ButtonMenu* button_menu, InputType type) {
    furi_assert(button_menu);

    ButtonMenuItem* item = NULL;

    with_view_model(
        button_menu->view,
        ButtonMenuModel * model,
        {
            if(model->position < (ButtonMenuItemArray_size(model->items))) {
                item = ButtonMenuItemArray_get(model->items, model->position);
            }
        },
        false);

    if(item) {
        if(item->type == ButtonMenuItemTypeControl) {
            if(type == InputTypeShort) {
                if(item->callback) {
                    item->callback(item->callback_context, item->index, type);
                }
            }
        }
        if(item->type == ButtonMenuItemTypeCommon) {
            if((type == InputTypePress) || (type == InputTypeRelease)) {
                if(item->callback) {
                    item->callback(item->callback_context, item->index, type);
                }
            }
        }
    }
}

static bool button_menu_view_input_callback(InputEvent* event, void* context) {
    furi_assert(event);

    ButtonMenu* button_menu = context;
    bool consumed = false;

    if(event->key == InputKeyOk) {
        if((event->type == InputTypeRelease) || (event->type == InputTypePress)) {
            consumed = true;
            button_menu->freeze_input = (event->type == InputTypePress);
            button_menu_process_ok(button_menu, event->type);
        } else if(event->type == InputTypeShort) {
            consumed = true;
            button_menu_process_ok(button_menu, event->type);
        }
    }

    if(!button_menu->freeze_input &&
       ((event->type == InputTypeRepeat) || (event->type == InputTypeShort))) {
        switch(event->key) {
        case InputKeyUp:
            consumed = true;
            button_menu_process_up(button_menu);
            break;
        case InputKeyDown:
            consumed = true;
            button_menu_process_down(button_menu);
            break;
        case InputKeyRight:
            consumed = true;
            button_menu_process_right(button_menu);
            break;
        case InputKeyLeft:
            consumed = true;
            button_menu_process_left(button_menu);
            break;
        default:
            break;
        }
    }

    return consumed;
}

View* button_menu_get_view(ButtonMenu* button_menu) {
    furi_check(button_menu);
    return button_menu->view;
}

void button_menu_reset(ButtonMenu* button_menu) {
    furi_check(button_menu);

    with_view_model(
        button_menu->view,
        ButtonMenuModel * model,
        {
            ButtonMenuItemArray_reset(model->items);
            model->position = 0;
            model->header = (LocaleResource){0};
            model->scroll_counter = 0;
        },
        true);
}

void button_menu_set_header_ref(ButtonMenu* button_menu, LocaleResource header) {
    furi_check(button_menu);

    with_view_model(button_menu->view, ButtonMenuModel * model, { model->header = header; }, true);
}

void button_menu_set_header(ButtonMenu* button_menu, const char* header) {
    button_menu_set_header_ref(button_menu, locale_resource_literal(header));
}

ButtonMenuItem* button_menu_add_item_ref(
    ButtonMenu* button_menu,
    LocaleResource label,
    int32_t index,
    ButtonMenuItemCallback callback,
    ButtonMenuItemType type,
    void* callback_context) {
    ButtonMenuItem* item = NULL;
    furi_check(locale_resource_valid(label));
    furi_check(button_menu);

    with_view_model(
        button_menu->view,
        ButtonMenuModel * model,
        {
            item = ButtonMenuItemArray_push_new(model->items);
            item->label = label;
            item->index = index;
            item->type = type;
            item->callback = callback;
            item->callback_context = callback_context;
        },
        true);

    return item;
}

ButtonMenuItem* button_menu_add_item(
    ButtonMenu* button_menu,
    const char* label,
    int32_t index,
    ButtonMenuItemCallback callback,
    ButtonMenuItemType type,
    void* callback_context) {
    return button_menu_add_item_ref(
        button_menu, locale_resource_literal(label), index, callback, type, callback_context);
}

static void button_menu_process_timer_callback(void* context) {
    ButtonMenu* button_menu = context;
    with_view_model(
        button_menu->view, ButtonMenuModel * model, { model->scroll_counter++; }, true);
}

ButtonMenu* button_menu_alloc(void) {
    ButtonMenu* button_menu = malloc(sizeof(ButtonMenu));
    button_menu->view = view_alloc();
    view_set_orientation(button_menu->view, ViewOrientationVertical);
    view_set_context(button_menu->view, button_menu);
    view_allocate_model(button_menu->view, ViewModelTypeLocking, sizeof(ButtonMenuModel));
    view_set_draw_callback(button_menu->view, button_menu_view_draw_callback);
    view_set_input_callback(button_menu->view, button_menu_view_input_callback);

    with_view_model(
        button_menu->view,
        ButtonMenuModel * model,
        {
            ButtonMenuItemArray_init(model->items);
            model->position = 0;
            model->header = (LocaleResource){0};
            model->scroll_counter = 0;
            model->scroll_timer = furi_timer_alloc(
                button_menu_process_timer_callback, FuriTimerTypePeriodic, button_menu);
            furi_timer_start(model->scroll_timer, SCROLL_INTERVAL);
        },
        true);

    button_menu->freeze_input = false;
    return button_menu;
}

void button_menu_free(ButtonMenu* button_menu) {
    furi_check(button_menu);

    with_view_model(
        button_menu->view,
        ButtonMenuModel * model,
        {
            ButtonMenuItemArray_clear(model->items);
            furi_timer_stop(model->scroll_timer);
            furi_timer_free(model->scroll_timer);
        },
        true);
    view_free(button_menu->view);
    free(button_menu);
}

void button_menu_set_selected_item(ButtonMenu* button_menu, uint32_t index) {
    furi_check(button_menu);

    with_view_model(
        button_menu->view,
        ButtonMenuModel * model,
        {
            size_t item_position = 0;
            ButtonMenuItemArray_it_t it;
            for(ButtonMenuItemArray_it(it, model->items); !ButtonMenuItemArray_end_p(it);
                ButtonMenuItemArray_next(it), ++item_position) {
                if((uint32_t)ButtonMenuItemArray_cref(it)->index == index) {
                    model->position = item_position;
                    break;
                }
            }
        },
        true);
}
