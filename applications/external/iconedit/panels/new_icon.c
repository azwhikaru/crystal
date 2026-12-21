#include <gui/canvas.h>
#include <input/input.h>

#include "panels.h"
#include "../iconedit.h"
#include "../utils/draw.h"
#include "../utils/notification.h"
#include "../icon.h"
#include "canvas.h"
#include <iconedit_icons.h>

#define MAX_WIDTH  128
#define MAX_HEIGHT 64

static struct {
    int w;
    int h;
    uint8_t digits[6]; // 3 x 3
    uint8_t curr_digit;
    bool ok_enabled;
} newModel = {.w = 10, .h = 10, .digits = {0, 1, 0, 0, 1, 0}, .curr_digit = 1, .ok_enabled = true};

bool new_icon_check_digits() {
    newModel.w = newModel.digits[0] * 100 + newModel.digits[1] * 10 + newModel.digits[2];
    newModel.h = newModel.digits[3] * 100 + newModel.digits[4] * 10 + newModel.digits[5];
    if(newModel.w == 0 || newModel.h == 0) {
        return false;
    }
    if(newModel.w > MAX_WIDTH || newModel.h > MAX_HEIGHT) {
        return false;
    }
    return true;
}

void new_icon_draw(Canvas* canvas, void* context) {
    IconEdit* app = context;
    ie_draw_modal_panel_frame(canvas, 12, 8, 104, 46);

    canvas_set_font(canvas, FontSecondary);
    furi_string_set_str(app->text_line, L10N(Size));
    elements_scrollable_text_line_centered(
        canvas, 64, 20, 98, app->text_line, ELEMENTS_TEXT_SCROLL_AUTO, false, true);

    for(size_t i = 0; i < COUNT_OF(newModel.digits); ++i) {
        const int x = 25 + 10 * i + (i >= 3 ? 28 : 0);
        const char digit[] = {'0' + newModel.digits[i], 0};
        canvas_draw_str_aligned(canvas, x, 26, AlignCenter, AlignTop, digit);
        if(newModel.curr_digit == i) {
            canvas_draw_icon(canvas, x - 2, 22, &I_iet_smArrowU);
            canvas_draw_icon(canvas, x - 2, 38, &I_iet_smArrowD);
        }
    }
    canvas_draw_str_aligned(canvas, 64, 26, AlignCenter, AlignTop, L10N(Times));
    furi_string_set_str(app->text_line, new_icon_check_digits() ? L10N(ValidSize) : L10N(InvalidSize));
    elements_scrollable_text_line_centered(
        canvas, 64, 53, 98, app->text_line, ELEMENTS_TEXT_SCROLL_AUTO, false, true);

}

bool new_icon_input(InputEvent* event, void* context) {
    IconEdit* app = context;
    UNUSED(app);
    bool consumed = true;
    if(event->type == InputTypeShort) {
        switch(event->key) {
        case InputKeyLeft: {
            newModel.curr_digit -= newModel.curr_digit > 0;
            break;
        }
        case InputKeyRight: {
            newModel.curr_digit += newModel.curr_digit < 5;
            break;
        }
        case InputKeyUp:
            newModel.digits[newModel.curr_digit] = (newModel.digits[newModel.curr_digit] + 1) % 10;
            newModel.ok_enabled = new_icon_check_digits();
            break;
        case InputKeyDown:
            newModel.digits[newModel.curr_digit] = (newModel.digits[newModel.curr_digit] + 9) % 10;
            newModel.ok_enabled = new_icon_check_digits();
            break;
        case InputKeyOk:
            // set the new dimensions
            if(new_icon_check_digits()) {
                ie_icon_reset(app->icon, newModel.w, newModel.h, NULL);
                furi_string_set_str(app->icon->name, NEW_ICON_DEFAULT_NAME);
                canvas_free_canvas();
                canvas_alloc_canvas(newModel.w, newModel.h);
                // user just created a new icon, place them directly into Tools!
                tabbar_set_selected_tab(TabTools);
                app->panel = Panel_Tools;
                app->dirty = true;
            } else {
                notify_error(app);
            }
            break;
        case InputKeyBack:
            // bail - discard new file dimensions
            app->panel = Panel_File;
            break;
        default:
            break;
        }
    }
    return consumed;
}
