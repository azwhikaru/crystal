#pragma once

#include "elements.h"

size_t elements_line_width(Canvas* canvas, Align alignment, int32_t x);

#define ELEMENTS_TEXT_SCROLL_PERIOD_MS         600
#define ELEMENTS_TEXT_SCROLL_MARQUEE_GAP_CHARS 3
#define ELEMENTS_TEXT_SCROLL_PAGE_MS           2000
#define ELEMENTS_TEXT_SCROLL_PAGE_WAKE_MS      1000
#define ELEMENTS_TEXT_PAGE_PERIOD_MS           3000

/** Draw a list selection highlight (hollow anti-ghost frame or solid box). */
void elements_draw_selection_box(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    size_t w,
    size_t h,
    bool accent);

/** Draw a single line, advancing only through complete UTF-8 glyphs. */
void elements_draw_scroll_text(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    Align horizontal,
    size_t width,
    const char* text,
    size_t scroll);

/** Draw a bottom soft key while reserving its icon and tapered edges. */

/** Draw aligned lines through the last complete row before bottom, exclusive. */
void elements_multiline_text_bounded(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    Align horizontal,
    Align vertical,
    int32_t bottom,
    const char* text);

/** Measure one UTF-8 line and return the start of the next line. */
const char* elements_wrap_line(Canvas* canvas, const char* text, size_t width, const char** end);
