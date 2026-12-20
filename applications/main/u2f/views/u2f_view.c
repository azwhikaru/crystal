#include <locale/locale_strings.h>
#include "u2f_view.h"
#include <gui/elements.h>
#include <assets_icons.h>

struct U2fView {
    View* view;
    U2fOkCallback callback;
    void* context;
};

typedef struct {
    U2fViewMsg display_msg;
} U2fModel;

static void u2f_view_draw_callback(Canvas* canvas, void* _model) {
    U2fModel* model = _model;

    const Icon* face;
    const char* title;
    bool confirm = false;
    switch(model->display_msg) {
    case U2fMsgNotConnected:
        face = &I_Connect_me_62x31;
        title = L10N(U2fConnectToADevice);
        break;
    case U2fMsgIdle:
        face = &I_Connected_62x31;
        title = L10N(U2fConnected);
        break;
    case U2fMsgRegister:
        face = &I_Auth_62x31;
        title = L10N(U2fPressOKToRegister);
        confirm = true;
        break;
    case U2fMsgAuth:
        face = &I_Auth_62x31;
        title = L10N(U2fPressOKToAuthenticate);
        confirm = true;
        break;
    case U2fMsgSuccess:
        face = &I_Connected_62x31;
        title = L10N(U2fAuthenticationSuccessful);
        break;
    case U2fMsgError:
        face = &I_Error_62x31;
        title = L10N(U2fCertificateError);
        break;
    default:
        return;
    }

    canvas_set_font(canvas, FontSecondary);
    const size_t max_title_height = 12; // Leave room for the illustration and OK button.
    if(canvas_current_font_height(canvas) > max_title_height) canvas_set_font(canvas, FontCompact);
    const int32_t title_y = 1;
    const int32_t center = canvas_width(canvas) / 2;
    const int32_t drive_y = title_y + canvas_current_font_height(canvas) + 2;

    FuriString* fitted = NULL;
    if(canvas_string_width(canvas, title) > canvas_width(canvas) - 4) {
        fitted = furi_string_alloc_set_str(title);
        elements_string_fit_width(canvas, fitted, canvas_width(canvas) - 4);
        title = furi_string_get_cstr(fitted);
    }
    canvas_draw_str_aligned(canvas, center, title_y, AlignCenter, AlignTop, title);
    if(fitted) furi_string_free(fitted);

    canvas_draw_icon(canvas, center - 56, drive_y, &I_Drive_112x35);
    canvas_draw_icon(canvas, center - 42, drive_y + 1, face);
    if(confirm) {
        canvas_set_font(canvas, FontCompact);
        elements_button_center(canvas, L10N(CommonOK));
    }
}

static bool u2f_view_input_callback(InputEvent* event, void* context) {
    furi_assert(context);
    U2fView* u2f = context;
    bool consumed = false;

    if(event->type == InputTypeShort) {
        if(event->key == InputKeyOk) {
            consumed = true;
            if(u2f->callback != NULL) u2f->callback(InputTypeShort, u2f->context);
        }
    }

    return consumed;
}

U2fView* u2f_view_alloc(void) {
    U2fView* u2f = malloc(sizeof(U2fView));

    u2f->view = view_alloc();
    view_allocate_model(u2f->view, ViewModelTypeLocking, sizeof(U2fModel));
    view_set_context(u2f->view, u2f);
    view_set_draw_callback(u2f->view, u2f_view_draw_callback);
    view_set_input_callback(u2f->view, u2f_view_input_callback);

    return u2f;
}

void u2f_view_free(U2fView* u2f) {
    furi_assert(u2f);
    view_free(u2f->view);
    free(u2f);
}

View* u2f_view_get_view(U2fView* u2f) {
    furi_assert(u2f);
    return u2f->view;
}

void u2f_view_set_ok_callback(U2fView* u2f, U2fOkCallback callback, void* context) {
    furi_assert(u2f);
    furi_assert(callback);
    with_view_model(
        u2f->view,
        U2fModel * model,
        {
            UNUSED(model);
            u2f->callback = callback;
            u2f->context = context;
        },
        false);
}

void u2f_view_set_state(U2fView* u2f, U2fViewMsg msg) {
    with_view_model(u2f->view, U2fModel * model, { model->display_msg = msg; }, true);
}
