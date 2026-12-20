#pragma once

#include "elements.h"

size_t elements_line_width(Canvas* canvas, Align alignment, int32_t x);

/** Draw a single line within an advance-width budget, trimming at a UTF-8 boundary if needed. */
void elements_draw_fitted_text(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    Align horizontal,
    Align vertical,
    size_t width,
    const char* text);

/** Draw aligned lines through the last complete row before bottom, exclusive. */
void elements_multiline_text_bounded(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    Align horizontal,
    Align vertical,
    int32_t bottom,
    const char* text);
