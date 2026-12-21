#include <locale/locale_strings.h>
#include <gui/elements.h>
#include "connect_view.h"

void draw_connect_view(Canvas* canvas) {
    canvas_set_font(canvas, FontSecondary);
    elements_draw_fitted_text(canvas, 2, 2, AlignLeft, AlignTop, 124, L10N(Waiting));

    elements_draw_fitted_text(canvas, 2, 31, AlignLeft, AlignTop, 89, L10N(DesktopApp));
    elements_draw_fitted_text(canvas, 2, 46, AlignLeft, AlignTop, 89, L10N(ScanCode));
    canvas_draw_icon(canvas, 94, 30, &I_qr_33px);
}
