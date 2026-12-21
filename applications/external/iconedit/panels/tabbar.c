#include <gui/canvas.h>
#include <input/input.h>

#include "panels.h"
#include "../iconedit.h"
#include "../utils/draw.h"

static const LocaleResource TAB_NAMES[] = {
    L10N_REF(TabFile), L10N_REF(TabTools), L10N_REF(TabHelp), L10N_REF(TabAbout),
};

const Tab Tab_LEFT[Tab_COUNT] = {Tab_NONE, TabFile, TabTools, TabHelp};
const Tab Tab_RIGHT[Tab_COUNT] = {TabTools, TabHelp, TabAbout, Tab_NONE};

const PanelType Tab2Panel[Tab_COUNT] = {Panel_File, Panel_Tools, Panel_Help, Panel_About};

static struct {
    Tab tab;
} tabModel = {.tab = TabTools};

Tab tabbar_get_selected_tab() {
    return tabModel.tab;
}

void tabbar_set_selected_tab(Tab tab) {
    tabModel.tab = tab;
}

void tabbar_draw(Canvas* canvas, void* context) {
    IconEdit* app = context;

    canvas_set_font(canvas, FontSecondary);
    for(Tab tab = Tab_START; tab < Tab_COUNT; ++tab) {
        const int x = tab * 16;
        if(tab == tabModel.tab) {
            canvas_set_color(canvas, ColorBlack);
            canvas_draw_rbox(canvas, 0, 0, 62, 14, 2);
            canvas_set_color(canvas, ColorWhite);
            furi_string_set_str(app->text_line, locale_resource_text(TAB_NAMES[tab]));
            elements_scrollable_text_line_centered(
                canvas, 31, 12, 53, app->text_line, ELEMENTS_TEXT_SCROLL_AUTO, false, true);
            canvas_set_color(canvas, ColorBlack);
        }

        // Four navigation markers show where the current tab sits.
        canvas_draw_box(canvas, x + 3, 16, tab == tabModel.tab ? 10 : 4, 1);
    }
}

bool tabbar_input(InputEvent* event, void* context) {
    IconEdit* app = context;
    UNUSED(app);
    bool handled = true;
    if(event->type == InputTypeShort) {
        switch(event->key) {
        case InputKeyLeft: {
            Tab new_tab = Tab_LEFT[tabModel.tab];
            if(new_tab != Tab_NONE) {
                tabModel.tab = new_tab;
            }
            break;
        }
        case InputKeyRight: {
            Tab new_tab = Tab_RIGHT[tabModel.tab];
            if(new_tab != Tab_NONE) {
                tabModel.tab = new_tab;
            }
            break;
        }
        case InputKeyOk:
        case InputKeyDown:
            app->panel = Tab2Panel[tabModel.tab];
            break;
        case InputKeyBack:
            handled = false;
            break;
        default:
            break;
        }
    }
    return handled;
}
