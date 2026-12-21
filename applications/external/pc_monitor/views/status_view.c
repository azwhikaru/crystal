#include <locale/locale_strings.h>
#include <gui/elements.h>
#include "status_view.h"

void draw_status_view(Canvas* canvas, void* ctx) {
    PcMonitorApp* app = ctx;

    canvas_set_font(canvas, FontSecondary);
    elements_draw_fitted_text(
        canvas,
        64,
        32,
        AlignCenter,
        AlignCenter,
        120,
        app->bt_state == BtStateChecking ? L10N(Checking) :
        app->bt_state == BtStateInactive ? L10N(Inactive) :
        app->bt_state == BtStateLost     ? L10N(Lost) :
                                           L10N(NoData));
}
