#include <gui/canvas.h>
#include <input/input.h>

#include "panels.h"
#include "../iconedit.h"
#include "../utils/draw.h"
#include "../utils/notification.h"

#define LIST_LEN(x) (sizeof(x) / sizeof((x)[0]))

const DialogButton _BtnList_OK[] = {DialogBtn_OK};
const DialogButton _BtnList_OK_CANCEL[] = {DialogBtn_CANCEL, DialogBtn_OK};

const DialogButton* Dialog_PromptBtns[] = {
    _BtnList_OK,
    _BtnList_OK_CANCEL,
};
const int Dialog_PromptBtns_Count[] = {
    LIST_LEN(_BtnList_OK),
    LIST_LEN(_BtnList_OK_CANCEL),
};

static struct {
    FuriString* message;
    DialogPrompt prompt;
    DialogCallback callback;
    void* context;

    int button; // the currently / pressed button index
    PanelType called_from;
} dialogModel = {.message = NULL, .prompt = Dialog_OK, .button = DialogBtn_NONE};

void dialog_setup(const char* msg, DialogPrompt prompt, DialogCallback callback, void* context) {
    // setup message text
    if(dialogModel.message == NULL) {
        dialogModel.message = furi_string_alloc();
    }
    furi_string_set_str(dialogModel.message, msg);

    // setup prompt
    dialogModel.prompt = prompt;
    // set the default button index to the position of OK for this prompt
    dialogModel.button = -1;
    const DialogButton* list = Dialog_PromptBtns[prompt];
    for(int index = 0; index < Dialog_PromptBtns_Count[dialogModel.prompt]; index++) {
        if(list[index] == DialogBtn_OK) {
            dialogModel.button = index;
            break;
        }
    }
    assert(dialogModel.button != -1); // this is bad

    dialogModel.callback = callback;
    dialogModel.context = context;
}

void dialog_free_dialog(void) {
    if(dialogModel.message) {
        furi_string_free(dialogModel.message);
        dialogModel.message = NULL;
    }
}

void dialog_return_to_panel(void* context, DialogButton button) {
    UNUSED(button);
    IconEdit* app = context;
    app->panel = dialogModel.called_from;
}
void dialog_info_dialog(IconEdit* app, const char* msg, PanelType return_to) {
    dialogModel.called_from = return_to;
    app->panel = Panel_Dialog;
    dialog_setup(msg, Dialog_OK, dialog_return_to_panel, app);
}

DialogButton dialog_get_button() {
    if(dialogModel.button == -1) {
        assert(false);
        return DialogBtn_NONE;
    }
    assert(dialogModel.button < Dialog_PromptBtns_Count[dialogModel.prompt]);
    const DialogButton* list = Dialog_PromptBtns[dialogModel.prompt];
    return list[dialogModel.button];
}

void dialog_draw(Canvas* canvas, void* context) {
    IconEdit* app = context;
    if(!dialogModel.message) return;

    ie_draw_modal_panel_frame(canvas, 8, 10, 112, 44);
    canvas_set_font(canvas, FontSecondary);
    elements_scrollable_text_line_centered(
        canvas, 64, 28, 104, dialogModel.message, ELEMENTS_TEXT_SCROLL_AUTO, false, true);

    const int count = Dialog_PromptBtns_Count[dialogModel.prompt];
    for(int index = 0; index < count; ++index) {
        const int x = 64 - (count * 44 + (count - 1) * 6) / 2 + index * 50;
        const bool selected = dialogModel.button == index;
        if(selected) {
            canvas_draw_rbox(canvas, x, 35, 44, 15, 2);
            canvas_set_color(canvas, ColorWhite);
        } else {
            canvas_draw_rframe(canvas, x, 35, 44, 15, 2);
        }

        const bool confirm = Dialog_PromptBtns[dialogModel.prompt][index] == DialogBtn_OK;
        furi_string_set_str(app->text_line, confirm ? L10N(Confirm) : L10N(Cancel));
        elements_scrollable_text_line_centered(
            canvas, x + 22, 48, 38, app->text_line,
            selected ? ELEMENTS_TEXT_SCROLL_AUTO : 0, false, true);
        canvas_set_color(canvas, ColorBlack);
    }
}

bool dialog_input(InputEvent* event, void* context) {
    IconEdit* app = context;
    UNUSED(app);
    bool consumed = true;
    if(event->type == InputTypeShort) {
        switch(event->key) {
        case InputKeyLeft: {
            dialogModel.button -= dialogModel.button > 0;
            break;
        }
        case InputKeyRight: {
            dialogModel.button += dialogModel.button <
                                  Dialog_PromptBtns_Count[dialogModel.prompt] - 1;
            break;
        }
        case InputKeyOk:
            dialogModel.callback(
                dialogModel.context, Dialog_PromptBtns[dialogModel.prompt][dialogModel.button]);
            furi_string_free(dialogModel.message);
        dialogModel.message = NULL;
            dialogModel.message = NULL;
            break;
        // case InputKeyBack:
        //     // bail - discard new file dimensions
        //     app->panel = Panel_File;
        //     break;
        default:
            break;
        }
    }
    return consumed;
}
