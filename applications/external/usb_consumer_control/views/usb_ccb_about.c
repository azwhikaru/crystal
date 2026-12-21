#include <locale/locale_strings.h>
#include "usb_ccb_about.h"
#include <furi.h>
#include <furi_hal_usb_hid.h>
#include <gui/elements.h>

struct UsbCcbAbout {
    View* view;
};

typedef struct {
    bool left_pressed;
    bool up_pressed;
    bool right_pressed;
    bool down_pressed;
    bool ok_pressed;
    bool back_pressed;
    bool connected;
} UsbCcbAboutModel;

static void usb_ccb_about_draw_callback(Canvas* canvas, void* context) {
    furi_assert(context);

    canvas_set_font(canvas, FontSecondary);
    elements_draw_fitted_text(canvas, 0, MAX(7, (int32_t)canvas_current_font_ascent(canvas)), AlignLeft, AlignBottom, 128, L10N(UiAToolToSendUSBCCBs));
    elements_draw_fitted_text(canvas, 0, 16, AlignLeft, AlignBottom, 128, L10N(UiToLaunchControlApps));
    elements_draw_fitted_text(canvas, 0, 28, AlignLeft, AlignBottom, 128, L10N(UiForSecurityResearch));
    elements_draw_fitted_text(canvas, 0, 37, AlignLeft, AlignBottom, 128, L10N(UiOnlyUseWithPermission));
    elements_draw_fitted_text(canvas, 0, 49, AlignLeft, AlignBottom, 128, L10N(UiMoreInfoAtGithubCom));
    elements_draw_fitted_text(canvas, 0, 58, AlignLeft, AlignBottom, 128, L10N(UiPiraijaUsbHidAndRun));
}

static bool usb_ccb_about_input_callback(InputEvent* event, void* context) {
    furi_assert(context);
    bool consumed = false;

    if(event->type == InputTypeLong && event->key == InputKeyBack) {
        furi_hal_hid_kb_release_all();
    }

    return consumed;
}

UsbCcbAbout* usb_ccb_about_alloc() {
    UsbCcbAbout* usb_ccb_about = malloc(sizeof(UsbCcbAbout));
    usb_ccb_about->view = view_alloc();
    view_set_context(usb_ccb_about->view, usb_ccb_about);
    view_allocate_model(usb_ccb_about->view, ViewModelTypeLocking, sizeof(UsbCcbAboutModel));
    view_set_draw_callback(usb_ccb_about->view, usb_ccb_about_draw_callback);
    view_set_input_callback(usb_ccb_about->view, usb_ccb_about_input_callback);

    return usb_ccb_about;
}

void usb_ccb_about_free(UsbCcbAbout* usb_ccb_about) {
    furi_assert(usb_ccb_about);
    view_free(usb_ccb_about->view);
    free(usb_ccb_about);
}

View* usb_ccb_about_get_view(UsbCcbAbout* usb_ccb_about) {
    furi_assert(usb_ccb_about);
    return usb_ccb_about->view;
}

void usb_ccb_about_set_connected_status(UsbCcbAbout* usb_ccb_about, bool connected) {
    furi_assert(usb_ccb_about);
    with_view_model(
        usb_ccb_about->view, UsbCcbAboutModel * model, { model->connected = connected; }, true);
}
