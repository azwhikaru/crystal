#include <gui/elements.h>
#include <locale/locale_strings.h>
#include "infos_view.h"

void draw_infos_view(Canvas* canvas) {
    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_rframe(canvas, 0, 0, 128, 64, 3);
    canvas_set_font(canvas, FontSecondary);

    elements_draw_fitted_text(canvas, 3, 3, AlignLeft, AlignTop, 38, L10N(UiWiring));
    elements_draw_fitted_text(canvas, 43, 3, AlignLeft, AlignTop, 85, L10N(UiC0SCL));
    elements_draw_fitted_text(canvas, 43, 13, AlignLeft, AlignTop, 85, L10N(UiC1SDA));
    elements_draw_fitted_text(canvas, 43, 23, AlignLeft, AlignTop, 85, L10N(UiGNDGND));
    canvas_draw_icon(canvas, 15, 33, &I_Voltage_16x16);
    elements_draw_fitted_text(canvas, 30, 38, AlignLeft, AlignTop, 98, L10N(UiOnlyUse3v3Levels));
}
