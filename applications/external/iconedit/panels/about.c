#include <gui/canvas.h>
#include <input/input.h>
#include <toolbox/compress.h>

#include "panels.h"
#include "../utils/draw.h"
#include "../utils/file_utils.h"

#include "../iconedit.h"
#include <iconedit_icons.h>
#include <gui/icon_i.h>

void about_draw(Canvas* canvas, void* context) {
    IconEdit* app = context;

    canvas_set_font(canvas, FontSecondary);
    furi_string_set_str(app->text_line, L10N(AboutTitle));
    elements_scrollable_text_line(
        canvas, 3, 32, 91, app->text_line, ELEMENTS_TEXT_SCROLL_AUTO, false);
    furi_string_printf(app->text_line, L10N(Version), VERSION);
    elements_scrollable_text_line(canvas, 3, 45, 91, app->text_line, ELEMENTS_TEXT_SCROLL_AUTO, false);
    furi_string_set_str(app->text_line, L10N(AboutLink));
    elements_scrollable_text_line(
        canvas, 3, 59, 122, app->text_line, ELEMENTS_TEXT_SCROLL_AUTO, false);
    canvas_draw_icon(canvas, 108, 22, &I_iconedit);

}

bool about_input(InputEvent* event, void* context) {
    IconEdit* app = context;
    bool consumed = true;
    if(event->type == InputTypeShort) {
        switch(event->key) {
        case InputKeyUp:
        case InputKeyBack:
            app->panel = Panel_TabBar;
            break;
        default:
            break;
        }
    }
    return consumed;
}
