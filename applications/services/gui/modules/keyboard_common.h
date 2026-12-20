#pragma once

#include <gui/canvas.h>
#include <stdbool.h>

/** Draw the localized, fixed-size 22 x 11 keyboard confirmation key. */
void keyboard_draw_save(Canvas* canvas, uint8_t x, uint8_t y, bool selected);
