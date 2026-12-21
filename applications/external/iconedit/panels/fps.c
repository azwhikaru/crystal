#include <gui/canvas.h>
#include <input/input.h>

#include "panels.h"
#include "../iconedit.h"
#include "../utils/draw.h"
#include "../utils/notification.h"
#include <iconedit_icons.h>

static uint8_t fps = 4;

void fps_set_fps(uint8_t new_fps) {
    fps = new_fps;
}

uint8_t fps_get_fps() {
    return fps;
}

void fps_draw(Canvas* canvas, void* context) {
    IconEdit* app = context;
    ie_draw_modal_panel_frame(canvas, 23, 19, 82, 26);
    furi_string_printf(app->text_line, L10N(FpsValue), (unsigned)fps);
    canvas_set_font(canvas, FontSecondary);
    elements_scrollable_text_line_centered(
        canvas, 64, 37, 62, app->text_line, ELEMENTS_TEXT_SCROLL_AUTO, false, true);
    canvas_draw_icon(canvas, 23, 29, &I_iet_smArrowL);
    canvas_draw_icon(canvas, 100, 29, &I_iet_smArrowR);

}

bool fps_input(InputEvent* event, void* context) {
    IconEdit* app = context;
    bool consumed = true;
    if(event->type == InputTypeShort) {
        switch(event->key) {
        case InputKeyLeft: {
            if(fps - 1 < 1) {
                notify_error(app);
            } else {
                fps -= 1;
            }
            break;
        }
        case InputKeyRight: {
            if(fps + 1 > 15) {
                notify_error(app);
            } else {
                fps += 1;
            }
            break;
        }
        case InputKeyOk:
            app->icon->frame_rate = fps;
            app->panel = Panel_Tools;
            app->dirty = true;
            break;
        case InputKeyBack:
            app->panel = Panel_Tools;
            break;
        default:
            break;
        }
    }
    return consumed;
}
