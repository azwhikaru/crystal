#include "keyboard_common.h"
#include <gui/elements.h>
#include <locale/locale_strings.h>

void keyboard_draw_save(Canvas* canvas, uint8_t x, uint8_t y, bool selected) {
    canvas_set_color(canvas, ColorBlack);
    if(selected) {
        elements_slightly_rounded_box(canvas, x, y, 22, 11);
        canvas_set_color(canvas, ColorWhite);
    } else {
        elements_slightly_rounded_frame(canvas, x, y, 22, 11);
    }

    canvas_set_font(canvas, FontKeyboard);
    const char* label = L10N(GuiKeyboardSave);
    if(canvas_string_width(canvas, label) <= 20) {
        canvas_draw_str_aligned(canvas, x + 11, y + 8, AlignCenter, AlignBottom, label);
    } else {
        // The key cannot grow without covering adjacent keys. A check mark
        // communicates the same action for languages with a longer label.
        canvas_draw_line(canvas, x + 5, y + 5, x + 9, y + 8);
        canvas_draw_line(canvas, x + 9, y + 8, x + 16, y + 2);
    }
    canvas_set_color(canvas, ColorBlack);
}
