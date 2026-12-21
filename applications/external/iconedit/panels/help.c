#include <gui/canvas.h>
#include <input/input.h>

#include "panels.h"
#include "../iconedit.h"

#define LINE_COUNT 3
#define LINE_HEIGHT 13

static const LocaleResource help_text[] = {
    L10N_REF(HelpDrawing),
    L10N_REF(HelpPixel),
    L10N_REF(HelpShapes),
    L10N_REF(HelpShapeStart),
    L10N_REF(HelpShapeMove),
    L10N_REF(HelpShapeEnd),
    L10N_REF(HelpShapeCancel),
    L10N_REF(HelpPlayback),
    L10N_REF(HelpPause),
    L10N_REF(HelpZoom),
    L10N_REF(HelpFrames),
    L10N_REF(HelpFormats),
    L10N_REF(HelpSave),
    L10N_REF(HelpPath),
    L10N_REF(SendTo),
    L10N_REF(HelpUsb),
    L10N_REF(HelpSendC),
    L10N_REF(HelpSendImage),
    L10N_REF(HelpReceiver),
    L10N_REF(HelpGithub),
    L10N_REF(HelpProjectHost),
    L10N_REF(HelpProjectPath),
};

static const int help_text_num_lines = COUNT_OF(help_text);
static int top_line;

void help_draw(Canvas* canvas, void* context) {
    IconEdit* app = context;
    canvas_set_font(canvas, FontSecondary);
    for(int row = 0; row < LINE_COUNT; ++row) {
        furi_string_set_str(app->text_line, locale_resource_text(help_text[top_line + row]));
        elements_scrollable_text_line(
            canvas, 2, 31 + row * LINE_HEIGHT, 122, app->text_line, ELEMENTS_TEXT_SCROLL_AUTO, false);
    }
    elements_scrollbar_pos(canvas, 127, 20, 43, top_line, help_text_num_lines - LINE_COUNT + 1);
}

bool help_input(InputEvent* event, void* context) {
    IconEdit* app = context;
    bool consumed = true;
    if(event->type == InputTypeShort || event->type == InputTypeRepeat) {
        switch(event->key) {
        case InputKeyUp: {
            if(top_line == 0) {
                app->panel = Panel_TabBar;
            } else {
                top_line--;
            }
            break;
        }
        case InputKeyDown: {
            if(top_line < help_text_num_lines - LINE_COUNT) {
                top_line++;
            }
            break;
        }
        case InputKeyBack:
            app->panel = Panel_TabBar;
            break;
        default:
            break;
        }
    }
    return consumed;
}
