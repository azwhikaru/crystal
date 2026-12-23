#include <locale/locale_strings.h>
#include <gui/elements.h>
#include <malloc.h>

#include <furi.h>
#include <gui/gui.h>
#include <dialogs/dialogs.h>
#include <storage/storage.h>
#include <cli/cli.h>
#include <cli/cli_vcp.h>

#include <mp_flipper_runtime.h>
#include <mp_flipper_compiler.h>

#include "upython.h"
#include "upython_icons.h"

static void on_input(InputEvent* event, void* ctx) {
    UNUSED(ctx);

    InputKey key = event->key;
    InputType type = event->type;

    if(type != InputTypeRelease) {
        return;
    }

    switch(key) {
    case InputKeyOk:
        action = ActionOpen;
        break;
    case InputKeyBack:
        action = ActionExit;
        break;
    default:
        break;
    }
}

bool upython_confirm_exit_action() {
    DialogsApp* dialogs = furi_record_open(RECORD_DIALOGS);

    DialogMessage* message = dialog_message_alloc();

    dialog_message_set_text_ref(message, L10N_REF(ExitConfirm), 64, 32, AlignCenter, AlignCenter);
    dialog_message_set_buttons_ref(message, L10N_REF(Yes), (LocaleResource){0}, L10N_REF(No));

    DialogMessageButton button = dialog_message_show(dialogs, message);

    dialog_message_free(message);

    furi_record_close(RECORD_DIALOGS);

    return button == DialogMessageButtonLeft;
}

bool upython_select_python_file(FuriString* file_path) {
    DialogsApp* dialogs = furi_record_open(RECORD_DIALOGS);

    DialogsFileBrowserOptions browser_options;

    dialog_file_browser_set_basic_options(&browser_options, ".py", NULL);

    browser_options.hide_ext = false;
    browser_options.base_path = STORAGE_EXT_PATH_PREFIX;

    bool result = dialog_file_browser_show(dialogs, file_path, file_path, &browser_options);

    furi_record_close(RECORD_DIALOGS);

    return result;
}

static void draw_splash(Canvas* canvas, void* context) {
    UNUSED(context);
    canvas_clear(canvas);
    canvas_draw_icon(canvas, 0, 0, &I_splash);
    canvas_draw_icon(canvas, 82, 17, &I_qrcode);
    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontSecondary);
    elements_draw_fitted_text(canvas, 96, 2, AlignCenter, AlignTop, 64, L10N(Title));
    canvas_draw_rframe(canvas, 64, 47, 31, 17, 2);
    elements_draw_fitted_text(canvas, 79, 55, AlignCenter, AlignCenter, 27, L10N(Exit));
    canvas_draw_rframe(canvas, 97, 47, 31, 17, 2);
    elements_draw_fitted_text(canvas, 112, 55, AlignCenter, AlignCenter, 27, L10N(Open));
}

Action upython_splash_screen() {
    if(action != ActionNone) {
        return action;
    }

    Gui* gui = furi_record_open(RECORD_GUI);
    ViewPort* view_port = view_port_alloc();
    view_port_draw_callback_set(view_port, draw_splash, NULL);
    view_port_input_callback_set(view_port, on_input, NULL);
    gui_add_view_port(gui, view_port, GuiLayerFullscreen);

    while(action == ActionNone) {
        furi_delay_ms(1);
    }

    gui_remove_view_port(gui, view_port);
    view_port_free(view_port);
    furi_record_close(RECORD_GUI);

    return action;
}
