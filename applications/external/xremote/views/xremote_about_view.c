/*!
 *  @file flipper-xremote/views/xremote_about_view.c
    @license This project is released under the GNU GPLv3 License
 *  @copyright (c) 2023 Sandro Kalatozishvili (s.kalatoz@gmail.com)
 *
 * @brief View functionality for version and additional information.
 */

#include <gui/elements.h>
#include <locale/locale_strings.h>
#include "xremote_about_view.h"
#include "../xremote.h"

static void xremote_about_view_draw_vertical(Canvas* canvas, XRemoteViewModel* model) {
    UNUSED(model);
    char version[32];

    canvas_set_font(canvas, FontSecondary);
    xremote_get_version(version, sizeof(version));

    elements_draw_fitted_text(canvas, 0, 30, AlignLeft, AlignTop, 33, L10N(UiVersion));
    canvas_draw_str_aligned(canvas, 35, 30, AlignLeft, AlignTop, version);

    elements_draw_fitted_text(canvas, 0, 40, AlignLeft, AlignTop, 128, L10N(UiLicenseGPLv3));
    elements_draw_fitted_text(canvas, 0, 50, AlignLeft, AlignTop, 128, L10N(UiAuthorKala13x));

    elements_slightly_rounded_frame(canvas, 9, 78, 45, 33);
    elements_draw_fitted_text(canvas, 0, 69, AlignLeft, AlignTop, 128, L10N(UiContact));
    elements_draw_fitted_text(canvas, 13, 80, AlignLeft, AlignTop, 115, L10N(UiSKalatoz));
    elements_draw_fitted_text(canvas, 28, 91, AlignLeft, AlignTop, 100, L10N(UiText));
    elements_draw_fitted_text(canvas, 11, 100, AlignLeft, AlignTop, 117, L10N(UiGmailCom));
}

static void xremote_about_view_draw_horizontal(Canvas* canvas, XRemoteViewModel* model) {
    UNUSED(model);
    char version[32];

    canvas_set_font(canvas, FontSecondary);
    xremote_get_version(version, sizeof(version));

    elements_draw_fitted_text(canvas, 0, 0, AlignLeft, AlignTop, 33, L10N(UiVersion));
    canvas_draw_str_aligned(canvas, 35, 0, AlignLeft, AlignTop, version);

    elements_draw_fitted_text(canvas, 0, 10, AlignLeft, AlignTop, 128, L10N(UiLicenseGPLv3));
    elements_draw_fitted_text(canvas, 0, 20, AlignLeft, AlignTop, 128, L10N(UiAuthorKala13x));

    elements_slightly_rounded_frame(canvas, 8, 30, 45, 33);
    elements_draw_fitted_text(canvas, 0, 69, AlignLeft, AlignTop, 128, L10N(UiContact));
    elements_draw_fitted_text(canvas, 12, 32, AlignLeft, AlignTop, 116, L10N(UiSKalatoz));
    elements_draw_fitted_text(canvas, 27, 43, AlignLeft, AlignTop, 101, L10N(UiText));
    elements_draw_fitted_text(canvas, 10, 52, AlignLeft, AlignTop, 118, L10N(UiGmailCom));
}

static void xremote_about_view_draw_callback(Canvas* canvas, void* context) {
    furi_assert(context);
    XRemoteViewModel* model = context;
    XRemoteAppContext* app_ctx = model->context;
    XRemoteViewDrawFunction xremote_about_view_draw_body;

    ViewOrientation orientation = app_ctx->app_settings->orientation;
    xremote_about_view_draw_body = orientation == ViewOrientationVertical ?
                                       xremote_about_view_draw_vertical :
                                       xremote_about_view_draw_horizontal;

    xremote_canvas_draw_header(canvas, orientation, "About");
    xremote_about_view_draw_body(canvas, model);
    xremote_canvas_draw_exit_footer(canvas, orientation, "Press to exit");
}

XRemoteView* xremote_about_view_alloc(void* app_ctx) {
    XRemoteView* view = xremote_view_alloc(app_ctx, NULL, xremote_about_view_draw_callback);

    with_view_model(
        xremote_view_get_view(view), XRemoteViewModel * model, { model->context = app_ctx; }, true);

    return view;
}
