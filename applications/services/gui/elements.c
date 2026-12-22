#include <locale/locale_strings.h>
#include "elements_i.h"
#include "modules/list_layout_i.h"
#include <m-core.h>
#include <assets_icons.h>
#include <furi_hal_resources.h>
#include <furi_hal.h>
#include <toolbox/utf8.h>

#include <gui/canvas_i.h>
#include <gui/icon_i.h>
#include <gui/icon_animation_i.h>

#include <furi.h>

#include <math.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#include <momentum/settings.h>

typedef struct {
    size_t width;
    int32_t leading_min;
    int32_t leading_default;
    size_t height;
    size_t descender;
    size_t len;
    const char* text;
} ElementTextBoxLine;

void elements_progress_bar(Canvas* canvas, int32_t x, int32_t y, size_t width, float progress) {
    furi_check(canvas);
    furi_check((progress >= 0.0f) && (progress <= 1.0f));
    size_t height = 9;

    float progress_width = roundf(progress * (width - 2));

    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, x + 1, y + 1, width - 2, height - 2);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_rframe(canvas, x, y, width, height, 3);

    canvas_draw_box(canvas, x + 1, y + 1, progress_width, height - 2);
}

void elements_progress_bar_with_text(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    size_t width,
    float progress,
    const char* text) {
    furi_check(canvas);
    furi_check((progress >= 0.0f) && (progress <= 1.0f));
    size_t height = 11;

    float progress_width = roundf(progress * (width - 2));

    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, x + 1, y + 1, width - 2, height - 2);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_rframe(canvas, x, y, width, height, 3);

    canvas_draw_box(canvas, x + 1, y + 1, progress_width, height - 2);

    canvas_set_color(canvas, ColorXOR);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str_aligned(canvas, x + width / 2, y + height / 2, AlignCenter, AlignCenter, text);
}

void elements_scrollbar_pos(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    size_t height,
    size_t pos,
    size_t total) {
    furi_check(canvas);

    // prevent overflows
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, x - 3, y, 3, height);

    // dot line
    canvas_set_color(canvas, ColorBlack);
    for(int32_t i = y; i < (int32_t)height + y; i += 2) {
        canvas_draw_dot(canvas, x - 2, i);
    }

    // Position block
    if(total) {
        float block_h = ((float)height) / total;
        canvas_draw_box(canvas, x - 3, y + (block_h * pos), 3, MAX(block_h, 1));
    }
}

void elements_scrollbar_horizontal(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    size_t width,
    size_t pos,
    size_t total) {
    furi_check(canvas);

    // prevent overflows
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, x, y - 3, width, 3);

    // dot line
    canvas_set_color(canvas, ColorBlack);
    for(size_t i = x; i < width + x; i += 2) {
        canvas_draw_dot(canvas, i, y - 2);
    }

    // Position block
    if(total) {
        float block_w = ((float)width) / total;
        canvas_draw_box(canvas, x + (block_w * pos), y - 3, MAX(block_w, 1), 3);
    }
}

void elements_scrollbar(Canvas* canvas, size_t pos, size_t total) {
    furi_check(canvas);

    size_t width = canvas_width(canvas);
    size_t height = canvas_height(canvas);

    // prevent overflows
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, width - 3, 0, 3, height);

    // dot line
    canvas_set_color(canvas, ColorBlack);
    for(size_t i = 0; i < height; i += 2) {
        canvas_draw_dot(canvas, width - 2, i);
    }

    // Position block
    if(total) {
        float block_h = ((float)height) / total;
        canvas_draw_box(canvas, width - 3, block_h * pos, 3, MAX(block_h, 1));
    }
}

void elements_frame(Canvas* canvas, int32_t x, int32_t y, size_t width, size_t height) {
    furi_check(canvas);

    canvas_draw_line(canvas, x + 2, y, x + width - 2, y);
    canvas_draw_line(canvas, x + 1, y + height - 1, x + width, y + height - 1);
    canvas_draw_line(canvas, x + 2, y + height, x + width - 1, y + height);

    canvas_draw_line(canvas, x, y + 2, x, y + height - 2);
    canvas_draw_line(canvas, x + width - 1, y + 1, x + width - 1, y + height - 2);
    canvas_draw_line(canvas, x + width, y + 2, x + width, y + height - 2);

    canvas_draw_dot(canvas, x + 1, y + 1);
}

void elements_button_bounded(Canvas* canvas, const char* text, Align alignment, size_t width) {
    const bool center = alignment == AlignCenter;
    const bool right = alignment == AlignRight;
    const Icon* icon = center ? &I_ButtonCenter_7x7 :
                                (right ? &I_ButtonRight_4x7 : &I_ButtonLeft_4x7);
    const size_t padding = center ? 1 : 3;
    const size_t icon_space = icon->width + 3;
    const size_t body_margin = 2 * padding + icon_space;
    const size_t edges = center ? 6 : 3;
    if(width < body_margin + edges) return;

    const size_t text_width = MIN(canvas_string_width(canvas, text), width - body_margin - edges);
    const int32_t body_width = text_width + body_margin;
    const int32_t descender = MAX(2u, canvas_current_font_descender(canvas));
    const int32_t height = MAX(12u, canvas_current_font_height(canvas) + 1);
    const int32_t y = canvas_height(canvas);
    const int32_t right_edge = canvas_width(canvas) - body_width;
    const int32_t x = center ? right_edge / 2 : (right ? right_edge : 0);
    const int32_t baseline = y - descender - 1;

    canvas_draw_box(canvas, x, y - height, body_width, height);
    for(int32_t edge = 0; edge < 3; edge++) {
        if(center || right) {
            canvas_draw_line(canvas, x - edge - 1, y, x - edge - 1, y - height + edge);
        }
        if(!right) {
            canvas_draw_line(
                canvas, x + body_width + edge, y, x + body_width + edge, y - height + edge);
        }
    }

    canvas_invert_color(canvas);
    const int32_t icon_x = right ? x + body_width - padding - icon->width : x + padding;
    const int32_t icon_y = y - height + (height - (int32_t)icon->height + 1) / 2;
    canvas_draw_icon(canvas, icon_x, icon_y, icon);
    elements_draw_scroll_text(
        canvas,
        x + padding + (right ? 0 : icon_space),
        baseline,
        AlignLeft,
        text_width,
        text,
        ELEMENTS_TEXT_SCROLL_AUTO);
    canvas_invert_color(canvas);
}

void elements_button_left(Canvas* canvas, const char* str) {
    elements_button_bounded(canvas, str, AlignLeft, canvas_width(canvas));
}

void elements_button_right(Canvas* canvas, const char* str) {
    elements_button_bounded(canvas, str, AlignRight, canvas_width(canvas));
}

void elements_button_up(Canvas* canvas, const char* str) {
    furi_check(canvas);

    const Icon* icon = &I_ButtonUp_7x4;

    const size_t button_height = MAX(12u, canvas_current_font_height(canvas) + 2);
    const size_t vertical_offset = MAX(2u, canvas_current_font_descender(canvas)) + 1;
    const size_t horizontal_offset = 3;
    const size_t string_width = canvas_string_width(canvas, str);
    const int32_t icon_h_offset = 3;
    const int32_t icon_width_with_offset = icon_get_width(icon) + icon_h_offset;
    const int32_t icon_v_offset =
        (int32_t)button_height - ((int32_t)button_height - (int32_t)icon_get_height(icon)) / 2;
    const size_t button_width = string_width + horizontal_offset * 2 + icon_width_with_offset;

    const int32_t x = 0;
    const int32_t y = 0 + button_height;

    int32_t line_x = x + button_width;
    int32_t line_y = y - button_height;

    canvas_draw_box(canvas, x, line_y, button_width, button_height);
    canvas_draw_line(canvas, line_x + 0, line_y, line_x + 0, y - 1);
    canvas_draw_line(canvas, line_x + 1, line_y, line_x + 1, y - 2);
    canvas_draw_line(canvas, line_x + 2, line_y, line_x + 2, y - 3);

    canvas_invert_color(canvas);
    canvas_draw_icon(canvas, x + horizontal_offset, y - icon_v_offset, icon);
    canvas_draw_str(
        canvas, x + horizontal_offset + icon_width_with_offset, y - vertical_offset, str);
    canvas_invert_color(canvas);
}

void elements_button_down(Canvas* canvas, const char* str) {
    furi_check(canvas);

    const Icon* icon = &I_ButtonDown_7x4;

    const size_t button_height = MAX(12u, canvas_current_font_height(canvas) + 2);
    const size_t vertical_offset = MAX(2u, canvas_current_font_descender(canvas)) + 1;
    const size_t horizontal_offset = 3;
    const size_t string_width = canvas_string_width(canvas, str);
    const int32_t icon_h_offset = 3;
    const int32_t icon_width_with_offset = icon_get_width(icon) + icon_h_offset;
    const int32_t icon_v_offset =
        (int32_t)button_height - ((int32_t)button_height - (int32_t)icon_get_height(icon)) / 2;
    const size_t button_width = string_width + horizontal_offset * 2 + icon_width_with_offset;

    const int32_t x = canvas_width(canvas);
    const int32_t y = button_height;

    int32_t line_x = x - button_width;
    int32_t line_y = y - button_height;

    canvas_draw_box(canvas, line_x, line_y, button_width, button_height);
    canvas_draw_line(canvas, line_x - 1, line_y, line_x - 1, y - 1);
    canvas_draw_line(canvas, line_x - 2, line_y, line_x - 2, y - 2);
    canvas_draw_line(canvas, line_x - 3, line_y, line_x - 3, y - 3);

    canvas_invert_color(canvas);
    canvas_draw_str(canvas, x - button_width + horizontal_offset, y - vertical_offset, str);
    canvas_draw_icon(
        canvas, x - horizontal_offset - icon_get_width(icon), y - icon_v_offset, icon);
    canvas_invert_color(canvas);
}

void elements_button_center(Canvas* canvas, const char* str) {
    elements_button_bounded(canvas, str, AlignCenter, canvas_width(canvas));
}

size_t elements_line_width(Canvas* canvas, Align alignment, int32_t x) {
    int32_t canvas_size = canvas_width(canvas);
    x = CLAMP(x, canvas_size, 0);
    if(alignment == AlignLeft) return canvas_size - x;
    if(alignment == AlignRight) return x;
    furi_check(alignment == AlignCenter);
    return MIN(x, canvas_size - x) * 2;
}

// Return a byte count, always ending at a complete UTF-8 character.
// An over-wide glyph still consumes one character, so narrow areas make progress.
static size_t elements_get_max_bytes_to_fit(Canvas* canvas, const char* text, size_t width) {
    const char* cursor = text;
    size_t pixels = 0;
    while(*cursor && *cursor != '\n') {
        const char* next = cursor;
        size_t glyph_width = canvas_codepoint_width(canvas, utf8_next(&next));
        if(cursor != text && pixels + glyph_width > width) break;
        pixels += glyph_width;
        cursor = next;
    }
    return cursor - text;
}

static void elements_draw_span(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    const char* text,
    const char* end,
    size_t width) {
    while(text < end) {
        uint32_t codepoint = utf8_next(&text);
        size_t advance = canvas_codepoint_width(canvas, codepoint);
        if(advance > width) break;
        canvas_draw_codepoint(canvas, x, y, codepoint);
        x += advance;
        width -= advance;
    }
}

static size_t elements_text_scroll_step(Canvas* canvas) {
    canvas->text_scrolling = true;
    return (furi_get_tick() - canvas->text_scroll_started) /
           furi_ms_to_ticks(ELEMENTS_TEXT_SCROLL_PERIOD_MS);
}

static size_t elements_text_page_step(Canvas* canvas) {
    canvas->text_scrolling = true;
    return (furi_get_tick() - canvas->text_scroll_started) /
           furi_ms_to_ticks(ELEMENTS_TEXT_PAGE_PERIOD_MS);
}

// Keep words together when a space is available. CJK and over-wide words wrap by glyph.
const char* elements_wrap_line(Canvas* canvas, const char* text, size_t width, const char** end) {
    const char* next = text + elements_get_max_bytes_to_fit(canvas, text, width);
    *end = next;
    if(*next == '\n') return next + 1;
    if(!*next) return next;

    if((uint8_t)*next > ' ' && (uint8_t)*next < 0x80) {
        const char* word = next;
        while(word > text && (uint8_t)word[-1] > ' ' && (uint8_t)word[-1] < 0x80)
            word--;
        if(word > text + 1 && word[-1] == ' ') {
            *end = word - 1;
            return word;
        }
    }
    while(*next == ' ')
        next++;
    return next;
}

static size_t elements_wrapped_line_count(Canvas* canvas, const char* text, size_t width) {
    size_t count = 0;
    while(*text) {
        const char* end;
        text = elements_wrap_line(canvas, text, width, &end);
        count++;
    }
    return count;
}

static void elements_draw_wrapped_rows(
    Canvas* canvas,
    int32_t x,
    int32_t baseline,
    Align alignment,
    size_t width,
    size_t first,
    size_t count,
    const char* text) {
    const size_t line_height = canvas_current_font_height(canvas);
    for(size_t row = 0; *text && count; row++) {
        const char* end;
        const char* next = elements_wrap_line(canvas, text, width, &end);
        if(row >= first) {
            int32_t left = x;
            if(alignment != AlignLeft) {
                size_t pixels = 0;
                for(const char* cursor = text; cursor < end;) {
                    pixels += canvas_codepoint_width(canvas, utf8_next(&cursor));
                }
                left -= MIN(pixels, width) / (alignment == AlignCenter ? 2 : 1);
            }
            elements_draw_span(canvas, left, baseline, text, end, width);
            baseline += line_height;
            count--;
        }
        text = next;
    }
}

void elements_multiline_text_bounded(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    Align horizontal,
    Align vertical,
    int32_t bottom,
    const char* text) {
    furi_check(canvas);
    furi_check(text);

    if(horizontal == AlignLeft && x == 0 && canvas_width(canvas) >= 16) x = 2;
    if(horizontal == AlignRight && x >= (int32_t)canvas_width(canvas) &&
       canvas_width(canvas) >= 16) {
        x = (int32_t)canvas_width(canvas) - 2;
    }
    size_t width = elements_line_width(canvas, horizontal, x);
    if(horizontal == AlignLeft && x + (int32_t)width >= (int32_t)canvas_width(canvas) &&
       width > 2) {
        width -= 1;
    }
    if(!width || !*text) return;
    if(canvas_height(canvas) > 16) {
        const int32_t max_bottom = (int32_t)canvas_height(canvas) - 1;
        if(bottom > max_bottom) bottom = max_bottom;
    }

    const size_t lines = elements_wrapped_line_count(canvas, text, width);
    const int32_t line_height = canvas_current_font_height(canvas);
    const int32_t ascent = canvas_current_font_ascent(canvas);
    const int32_t descender = canvas_current_font_descender(canvas);
    int32_t baseline = y;
    if(vertical == AlignTop) {
        baseline += ascent;
    } else if(vertical == AlignCenter) {
        const int32_t center_descender = canvas->use_unicode_font ? descender : 0;
        baseline += (ascent - center_descender - line_height * (int32_t)(lines - 1)) / 2;
    } else {
        baseline -= line_height * (int32_t)(lines - 1);
    }
    if(y >= 0) baseline = MAX(ascent, baseline);
    if(baseline + descender > bottom) return;

    size_t rows = 1 + (bottom - baseline - descender) / line_height;
    if(vertical == AlignBottom && y >= ascent) rows = MIN(rows, 1u + (y - ascent) / line_height);
    const size_t pages = (lines + rows - 1) / rows;
    const size_t page = pages > 1 ? elements_text_page_step(canvas) % pages : 0;
    elements_draw_wrapped_rows(canvas, x, baseline, horizontal, width, page * rows, rows, text);
}

void elements_multiline_text_aligned(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    Align horizontal,
    Align vertical,
    const char* text) {
    elements_multiline_text_bounded(
        canvas, x, y, horizontal, vertical, canvas_height(canvas), text);
}

void elements_multiline_text(Canvas* canvas, int32_t x, int32_t y, const char* text) {
    furi_check(canvas);
    furi_check(text);

    size_t font_height = canvas_current_font_height(canvas);
    if(y >= 0 && y < (int32_t)canvas_current_font_ascent(canvas))
        y = canvas_current_font_ascent(canvas);
    FuriString* str;
    str = furi_string_alloc();
    const char* start = text;
    char* end;
    do {
        end = strchr(start, '\n');
        if(end) {
            furi_string_set_strn(str, start, end - start);
            start = end + 1;
        } else {
            furi_string_set(str, start);
        }
        canvas_draw_str(canvas, x, y, furi_string_get_cstr(str));
        y += font_height;
    } while(end && y + (int32_t)canvas_current_font_descender(canvas) <= (int32_t)canvas_height(canvas));
    furi_string_free(str);
}

void elements_multiline_text_framed(Canvas* canvas, int32_t x, int32_t y, const char* text) {
    furi_check(canvas);
    furi_check(text);

    size_t font_height = canvas_current_font_height(canvas);
    size_t str_width = canvas_string_width(canvas, text);

    // count \n's
    size_t lines = 1;
    const char* t = text;
    while(*t != '\0') {
        if(*t == '\n') {
            lines++;
            size_t temp_width = canvas_string_width(canvas, t + 1);
            str_width = temp_width > str_width ? temp_width : str_width;
        }
        t++;
    }

    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, x, y - font_height, str_width + 8, font_height * lines + 4);
    canvas_set_color(canvas, ColorBlack);
    elements_multiline_text(canvas, x + 4, y - 1, text);
    elements_frame(canvas, x, y - font_height, str_width + 8, font_height * lines + 4);
}

void elements_slightly_rounded_frame(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    size_t width,
    size_t height) {
    furi_check(canvas);
    canvas_draw_rframe(canvas, x, y, width, height, 1);
}

void elements_slightly_rounded_box(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    size_t width,
    size_t height) {
    furi_check(canvas);
    canvas_draw_rbox(canvas, x, y, width, height, 1);
}

void elements_bold_rounded_frame(Canvas* canvas, int32_t x, int32_t y, size_t width, size_t height) {
    furi_check(canvas);

    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, x + 2, y + 2, width - 3, height - 3);
    canvas_set_color(canvas, ColorBlack);

    canvas_draw_line(canvas, x + 3, y, x + width - 3, y);
    canvas_draw_line(canvas, x + 2, y + 1, x + width - 2, y + 1);

    canvas_draw_line(canvas, x, y + 3, x, y + height - 3);
    canvas_draw_line(canvas, x + 1, y + 2, x + 1, y + height - 2);

    canvas_draw_line(canvas, x + width, y + 3, x + width, y + height - 3);
    canvas_draw_line(canvas, x + width - 1, y + 2, x + width - 1, y + height - 2);

    canvas_draw_line(canvas, x + 3, y + height, x + width - 3, y + height);
    canvas_draw_line(canvas, x + 2, y + height - 1, x + width - 2, y + height - 1);

    canvas_draw_dot(canvas, x + 2, y + 2);
    canvas_draw_dot(canvas, x + 3, y + 2);
    canvas_draw_dot(canvas, x + 2, y + 3);

    canvas_draw_dot(canvas, x + width - 2, y + 2);
    canvas_draw_dot(canvas, x + width - 3, y + 2);
    canvas_draw_dot(canvas, x + width - 2, y + 3);

    canvas_draw_dot(canvas, x + 2, y + height - 2);
    canvas_draw_dot(canvas, x + 3, y + height - 2);
    canvas_draw_dot(canvas, x + 2, y + height - 3);

    canvas_draw_dot(canvas, x + width - 2, y + height - 2);
    canvas_draw_dot(canvas, x + width - 3, y + height - 2);
    canvas_draw_dot(canvas, x + width - 2, y + height - 3);
}

void elements_bubble(Canvas* canvas, int32_t x, int32_t y, size_t width, size_t height) {
    furi_check(canvas);
    canvas_draw_rframe(canvas, x + 4, y, width, height, 3);
    int32_t y_corner = y + height * 2 / 3;
    canvas_draw_line(canvas, x, y_corner, x + 4, y_corner - 4);
    canvas_draw_line(canvas, x, y_corner, x + 4, y_corner + 4);
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_line(canvas, x + 4, y_corner - 3, x + 4, y_corner + 3);
    canvas_set_color(canvas, ColorBlack);
}

void elements_bubble_str(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    const char* text,
    Align horizontal,
    Align vertical) {
    furi_check(canvas);
    furi_check(text);

    // The tail needs four pixels outside the body on its chosen edge.
    int32_t left = horizontal == AlignLeft ? 4 : 0;
    int32_t right = canvas_width(canvas) - (horizontal == AlignRight ? 4 : 0);
    int32_t top = (horizontal == AlignCenter && vertical == AlignTop) ? 4 : 0;
    int32_t bottom = canvas_height(canvas) -
                     ((horizontal == AlignCenter && vertical == AlignBottom) ? 4 : 0);
    size_t font_height = canvas_current_font_height(canvas);
    if(!*text || right - left <= 12 || bottom - top < (int32_t)font_height + 4) return;

    size_t text_width = right - left - 8;
    size_t max_lines = (bottom - top - 4) / font_height;
    const size_t total = elements_wrapped_line_count(canvas, text, text_width);
    const size_t pages = (total + max_lines - 1) / max_lines;
    const size_t first = pages > 1 ? elements_text_page_step(canvas) % pages * max_lines :
                                     0;
    const size_t lines = MIN(max_lines, total - first);
    size_t longest = 4;
    const char* cursor = text;
    for(size_t index = 0; index < first + lines; index++) {
        const char* end;
        const char* next = elements_wrap_line(canvas, cursor, text_width, &end);
        if(index >= first) {
            size_t pixels = 0;
            while(cursor < end)
                pixels += canvas_codepoint_width(canvas, utf8_next(&cursor));
            longest = MAX(longest, MIN(pixels, text_width));
        }
        cursor = next;
    }

    size_t frame_width = longest + 8;
    size_t frame_height = lines * font_height + 4;
    int32_t frame_x = CLAMP(x, right - (int32_t)frame_width, left);
    int32_t frame_y = CLAMP(y, bottom - (int32_t)frame_height, top);

    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, frame_x + 1, frame_y + 1, frame_width - 2, frame_height - 2);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_rframe(canvas, frame_x, frame_y, frame_width, frame_height, 1);
    int32_t baseline = frame_y + 2 + canvas_current_font_ascent(canvas);
    elements_draw_wrapped_rows(
        canvas, frame_x + 4, baseline, AlignLeft, text_width, first, lines, text);

    int32_t x1 = 0;
    int32_t x2 = 0;
    int32_t x3 = 0;
    int32_t y1 = 0;
    int32_t y2 = 0;
    int32_t y3 = 0;
    if((horizontal == AlignLeft) && (vertical == AlignTop)) {
        x1 = frame_x;
        y1 = frame_y;
        x2 = frame_x - 4;
        y2 = frame_y;
        x3 = frame_x;
        y3 = frame_y + 4;
        canvas_set_color(canvas, ColorWhite);
        canvas_draw_box(canvas, x2 + 2, y2 + 1, 2, 2);
        canvas_set_color(canvas, ColorBlack);
    } else if((horizontal == AlignLeft) && (vertical == AlignCenter)) {
        x1 = frame_x;
        y1 = frame_y + (frame_height - 1) / 2 - 4;
        x2 = frame_x - 4;
        y2 = frame_y + (frame_height - 1) / 2;
        x3 = frame_x;
        y3 = frame_y + (frame_height - 1) / 2 + 4;
        canvas_set_color(canvas, ColorWhite);
        canvas_draw_box(canvas, x2 + 2, y2 - 2, 2, 5);
        canvas_draw_dot(canvas, x2 + 1, y2);
        canvas_set_color(canvas, ColorBlack);
    } else if((horizontal == AlignLeft) && (vertical == AlignBottom)) {
        x1 = frame_x;
        y1 = frame_y + (frame_height - 1) - 4;
        x2 = frame_x - 4;
        y2 = frame_y + (frame_height - 1);
        x3 = frame_x;
        y3 = frame_y + (frame_height - 1);
        canvas_set_color(canvas, ColorWhite);
        canvas_draw_box(canvas, x2 + 2, y2 - 2, 2, 2);
        canvas_set_color(canvas, ColorBlack);
    } else if((horizontal == AlignRight) && (vertical == AlignTop)) {
        x1 = frame_x + (frame_width - 1);
        y1 = frame_y;
        x2 = frame_x + (frame_width - 1) + 4;
        y2 = frame_y;
        x3 = frame_x + (frame_width - 1);
        y3 = frame_y + 4;
        canvas_set_color(canvas, ColorWhite);
        canvas_draw_box(canvas, x2 - 3, y2 + 1, 2, 2);
        canvas_set_color(canvas, ColorBlack);
    } else if((horizontal == AlignRight) && (vertical == AlignCenter)) {
        x1 = frame_x + (frame_width - 1);
        y1 = frame_y + (frame_height - 1) / 2 - 4;
        x2 = frame_x + (frame_width - 1) + 4;
        y2 = frame_y + (frame_height - 1) / 2;
        x3 = frame_x + (frame_width - 1);
        y3 = frame_y + (frame_height - 1) / 2 + 4;
        canvas_set_color(canvas, ColorWhite);
        canvas_draw_box(canvas, x2 - 3, y2 - 2, 2, 5);
        canvas_draw_dot(canvas, x2 - 1, y2);
        canvas_set_color(canvas, ColorBlack);
    } else if((horizontal == AlignRight) && (vertical == AlignBottom)) {
        x1 = frame_x + (frame_width - 1);
        y1 = frame_y + (frame_height - 1) - 4;
        x2 = frame_x + (frame_width - 1) + 4;
        y2 = frame_y + (frame_height - 1);
        x3 = frame_x + (frame_width - 1);
        y3 = frame_y + (frame_height - 1);
        canvas_set_color(canvas, ColorWhite);
        canvas_draw_box(canvas, x2 - 3, y2 - 2, 2, 2);
        canvas_set_color(canvas, ColorBlack);
    } else if((horizontal == AlignCenter) && (vertical == AlignTop)) {
        x1 = frame_x + (frame_width - 1) / 2 - 4;
        y1 = frame_y;
        x2 = frame_x + (frame_width - 1) / 2;
        y2 = frame_y - 4;
        x3 = frame_x + (frame_width - 1) / 2 + 4;
        y3 = frame_y;
        canvas_set_color(canvas, ColorWhite);
        canvas_draw_box(canvas, x2 - 2, y2 + 2, 5, 2);
        canvas_draw_dot(canvas, x2, y2 + 1);
        canvas_set_color(canvas, ColorBlack);
    } else if((horizontal == AlignCenter) && (vertical == AlignBottom)) {
        x1 = frame_x + (frame_width - 1) / 2 - 4;
        y1 = frame_y + (frame_height - 1);
        x2 = frame_x + (frame_width - 1) / 2;
        y2 = frame_y + (frame_height - 1) + 4;
        x3 = frame_x + (frame_width - 1) / 2 + 4;
        y3 = frame_y + (frame_height - 1);
        canvas_set_color(canvas, ColorWhite);
        canvas_draw_box(canvas, x2 - 2, y2 - 3, 5, 2);
        canvas_draw_dot(canvas, x2, y2 - 1);
        canvas_set_color(canvas, ColorBlack);
    }

    if(horizontal == AlignCenter && vertical == AlignCenter) return;

    canvas_set_color(canvas, ColorWhite);
    canvas_draw_line(canvas, x3, y3, x1, y1);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_line(canvas, x1, y1, x2, y2);
    canvas_draw_line(canvas, x2, y2, x3, y3);
}

static void elements_trim_last_codepoint(FuriString* string) {
    const char* start = furi_string_get_cstr(string);
    size_t length = furi_string_size(string);
    if(length) furi_string_left(string, utf8_previous(start, start + length) - start);
}

void elements_string_fit_width(Canvas* canvas, FuriString* string, size_t width) {
    furi_check(canvas);
    furi_check(string);

    if(canvas_string_width(canvas, furi_string_get_cstr(string)) <= width) return;
    size_t dots_width = canvas_string_width(canvas, L10N(CommonEllipsis));
    if(width < dots_width) {
        while(canvas_string_width(canvas, furi_string_get_cstr(string)) > width) {
            elements_trim_last_codepoint(string);
        }
        return;
    }
    width -= dots_width;
    while(canvas_string_width(canvas, furi_string_get_cstr(string)) > width) {
        elements_trim_last_codepoint(string);
    }
    furi_string_cat(string, L10N(CommonEllipsis));
}

void elements_draw_selection_box(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    size_t w,
    size_t h,
    bool accent) {
    canvas_set_color(canvas, ColorBlack);
    if(momentum_settings.lcd_anti_ghost) {
        canvas_draw_rframe(canvas, x, y, w, h, 1);
        if(accent && h > 4) {
            canvas_draw_line(canvas, x + 1, y + 2, x + 1, y + (int32_t)h - 3);
        }
    } else {
        elements_slightly_rounded_box(canvas, x, y, w, h);
        canvas_set_color(canvas, ColorWhite);
    }
}

static const char* elements_next_scroll_page(Canvas* canvas, const char* text, const char* end, size_t width) {
    size_t used = 0;
    const char* cursor = text;
    while(cursor < end) {
        const char* prev = cursor;
        uint32_t codepoint = utf8_next(&cursor);
        size_t advance = canvas_codepoint_width(canvas, codepoint);
        if(prev > text && used + advance > width) return prev;
        used += advance;
        if(used >= width) break;
    }
    return cursor;
}

void elements_draw_scroll_text(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    Align horizontal,
    size_t width,
    const char* text,
    size_t scroll) {
    if(!width || !text || !*text) return;
    if(canvas_string_width(canvas, text) <= width) {
        canvas_draw_str_aligned(canvas, x, y, horizontal, AlignBottom, text);
        return;
    }

    if(horizontal == AlignCenter) x -= width / 2;
    if(horizontal == AlignRight) x -= width;

    const char* end = text + strlen(text);
    if(momentum_settings.text_scroll_mode == TextScrollPaged) {
        size_t pages = 0;
        const char* scan = text;
        while(scan < end) {
            const char* next = elements_next_scroll_page(canvas, scan, end, width);
            if(next <= scan) break;
            scan = next;
            pages++;
        }
        size_t page = 0;
        if(pages > 1) {
            if(scroll == ELEMENTS_TEXT_SCROLL_AUTO) {
                canvas->text_scrolling = true;
                page = ((furi_get_tick() - canvas->text_scroll_started) /
                        furi_ms_to_ticks(ELEMENTS_TEXT_SCROLL_PAGE_MS)) %
                       pages;
            } else if(scroll > 0) {
                page = (scroll / 6) % pages;
            }
        }
        const char* cursor = text;
        while(page-- && cursor < end) {
            const char* next = elements_next_scroll_page(canvas, cursor, end, width);
            if(next <= cursor) break;
            cursor = next;
        }
        elements_draw_span(canvas, x, y, cursor, end, width);
        return;
    }

    size_t hold = 2;
    if(scroll == ELEMENTS_TEXT_SCROLL_AUTO) {
        scroll = elements_text_scroll_step(canvas);
    } else {
        scroll /= 2;
        hold = 1;
    }

    if(momentum_settings.text_scroll_mode == TextScrollLoop) {
        size_t offset = 0;
        size_t glyph_count = 0;
        if(scroll > hold) {
            for(const char* cursor = text; cursor < end; glyph_count++)
                utf8_next(&cursor);
            const size_t cycle = glyph_count + ELEMENTS_TEXT_SCROLL_MARQUEE_GAP_CHARS;
            const size_t pos = scroll % (hold + cycle);
            if(pos > hold) offset = pos - hold;
        }
        if(offset == 0) {
            elements_draw_span(canvas, x, y, text, end, width);
            return;
        }

        const size_t gap_slot_px = MAX(canvas_codepoint_width(canvas, ' '), 6u);
        int32_t cursor_x = x;
        size_t remaining = width;

        if(offset < glyph_count) {
            const char* cursor = text;
            for(size_t i = 0; i < offset && cursor < end; i++)
                utf8_next(&cursor);
            while(cursor < end) {
                uint32_t codepoint = utf8_next(&cursor);
                size_t advance = canvas_codepoint_width(canvas, codepoint);
                if(advance > remaining) return;
                canvas_draw_codepoint(canvas, cursor_x, y, codepoint);
                cursor_x += (int32_t)advance;
                remaining -= advance;
            }
        }

        const size_t gap_slots =
            offset < glyph_count ?
                ELEMENTS_TEXT_SCROLL_MARQUEE_GAP_CHARS :
                (glyph_count + ELEMENTS_TEXT_SCROLL_MARQUEE_GAP_CHARS - offset);
        const size_t gap_px = gap_slots * gap_slot_px;
        if(gap_px >= remaining) return;
        cursor_x += (int32_t)gap_px;
        remaining -= gap_px;

        elements_draw_span(canvas, cursor_x, y, text, end, remaining);
        return;
    }

    if(scroll >= hold) {
        const char* suffix = end;
        size_t remaining = width;
        while(suffix > text) {
            const char* previous = utf8_previous(text, suffix);
            const char* next = previous;
            size_t advance = canvas_codepoint_width(canvas, utf8_next(&next));
            if(advance > remaining) break;
            remaining -= advance;
            suffix = previous;
        }

        size_t distance = 0;
        for(const char* cursor = text; cursor < suffix; distance++)
            utf8_next(&cursor);
        size_t step = scroll % (distance + 2 * hold);
        step -= MIN(step, hold);
        size_t skip = MIN(step, distance);
        while(skip-- && text < end)
            utf8_next(&text);
    }
    elements_draw_span(canvas, x, y, text, end, width);
}

void elements_draw_fitted_text(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    Align horizontal,
    Align vertical,
    size_t width,
    const char* text) {
    if(horizontal == AlignLeft && x == 0 && width > 3) {
        x = 2;
        width -= 2;
    }
    if(horizontal == AlignRight && x >= (int32_t)canvas_width(canvas) &&
       canvas_width(canvas) >= 16) {
        x = (int32_t)canvas_width(canvas) - 2;
    }
    const int32_t right = canvas_width(canvas) - x;
    if(x < 0 || right < 0) return;
    size_t available = right > 1 ? right - 1 : right;
    if(horizontal == AlignRight) available = x;
    if(horizontal == AlignCenter) available = 2 * MIN(x, right);
    const int32_t ascent = (int32_t)canvas_current_font_ascent(canvas);
    const int32_t descender =
        canvas->use_unicode_font ? (int32_t)canvas_current_font_descender(canvas) : 0;
    if(vertical == AlignTop) y += ascent;
    if(vertical == AlignCenter) y += (ascent - descender) / 2;
    const int32_t max_y = (canvas->use_unicode_font &&
                           canvas_height(canvas) > (size_t)(ascent + descender + 1)) ?
                              ((int32_t)canvas_height(canvas) - descender - 1) :
                              ((int32_t)canvas_height(canvas) - descender);
    if(y >= 0 && max_y >= ascent) {
        y = CLAMP(y, max_y, ascent);
    }
    elements_draw_scroll_text(
        canvas, x, y, horizontal, MIN(width, available), text, ELEMENTS_TEXT_SCROLL_AUTO);
}

void elements_scrollable_text_line(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    size_t width,
    FuriString* string,
    size_t scroll,
    bool ellipsis) {
    UNUSED(ellipsis);
    elements_draw_scroll_text(
        canvas, x, y, AlignLeft, width, furi_string_get_cstr(string), scroll);
}

void elements_scrollable_text_line_centered(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    size_t width,
    FuriString* string,
    size_t scroll,
    bool ellipsis,
    bool centered) {
    UNUSED(ellipsis);
    elements_draw_scroll_text(
        canvas,
        x,
        y,
        centered ? AlignCenter : AlignLeft,
        width,
        furi_string_get_cstr(string),
        scroll);
}

typedef struct {
    bool bold;
    bool mono;
    bool inverse;
    Font font;
} ElementTextStyle;

static bool elements_apply_text_marker(Canvas* canvas, ElementTextStyle* style, char marker) {
    if(marker == ELEMENTS_BOLD_MARKER) {
        style->bold = !style->bold;
    } else if(marker == ELEMENTS_MONO_MARKER) {
        style->mono = !style->mono;
    } else if(marker == ELEMENTS_INVERSE_MARKER) {
        style->inverse = !style->inverse;
    } else {
        return false;
    }
    style->font = style->mono ? FontKeyboard : (style->bold ? FontPrimary : FontSecondary);
    canvas_set_font(canvas, style->font);
    return true;
}

static void elements_text_box_include_font(
    Canvas* canvas,
    ElementTextBoxLine* line,
    Font font,
    bool inverse) {
    const CanvasFontParameters* params = canvas_get_font_params(canvas, font);
    line->height = MAX(line->height, (size_t)params->height);
    line->descender = MAX(line->descender, (size_t)params->descender);
    int32_t min_leading = params->leading_min + (inverse ? 2 : 0);
    int32_t default_leading = params->leading_default + (inverse ? 2 : 0);
    line->leading_min = MAX(line->leading_min, min_leading);
    line->leading_default = MAX(line->leading_default, default_leading);
    line->leading_min = MAX(line->leading_min, (int32_t)(line->height + line->descender));
    line->leading_default = MAX(line->leading_default, line->leading_min);
}

typedef struct {
    ElementTextBoxLine lines[ELEMENTS_MAX_LINES_NUM];
    size_t count;
    size_t min_height;
    size_t preferred_height;
} ElementTextBoxPage;

static const char* elements_layout_text_box_page(
    Canvas* canvas,
    ElementTextBoxPage* page,
    const char* cursor,
    size_t width,
    size_t height,
    ElementTextStyle* style) {
    page->count = 0;
    page->min_height = 0;
    page->preferred_height = 0;
    canvas_set_font(canvas, style->font);

    while(*cursor && page->count < ELEMENTS_MAX_LINES_NUM) {
        ElementTextBoxLine* line = &page->lines[page->count];
        *line = (ElementTextBoxLine){.text = cursor};
        ElementTextStyle next_style = *style;
        elements_text_box_include_font(canvas, line, style->font, style->inverse);

        while(*cursor && *cursor != '\n') {
            if(*cursor == '\e' && cursor[1] &&
               elements_apply_text_marker(canvas, &next_style, cursor[1])) {
                cursor += 2;
                elements_text_box_include_font(canvas, line, next_style.font, next_style.inverse);
                continue;
            }

            const char* next = cursor;
            uint32_t codepoint = utf8_next(&next);
            const size_t glyph_width = canvas_codepoint_width(canvas, codepoint);
            if(line->width && line->width + glyph_width > width) break;
            if(next_style.font == FontKeyboard && codepoint >= 0x80) {
                elements_text_box_include_font(canvas, line, FontSecondary, next_style.inverse);
            }
            line->width += glyph_width;
            cursor = next;
        }
        if(page->min_height + line->leading_min > height) return line->text;
        line->len = cursor - line->text;
        if(*cursor == '\n') cursor++;
        page->min_height += line->leading_min;
        page->preferred_height += line->leading_default;
        page->count++;
        *style = next_style;
    }
    return cursor;
}

void elements_text_box(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    size_t width,
    size_t height,
    Align horizontal,
    Align vertical,
    const char* text,
    bool paginate) {
    furi_check(canvas);
    if(!text || !*text || !width || !height) return;

    const int32_t canvas_w = (int32_t)canvas_width(canvas);
    const int32_t canvas_h = (int32_t)canvas_height(canvas);
    if(x >= canvas_w || y >= canvas_h) return;
    if(x < 0) {
        if((int32_t)width <= -x) return;
        width += x;
        x = 0;
    }
    if(y < 0) {
        if((int32_t)height <= -y) return;
        height += y;
        y = 0;
    }
    if(x + (int32_t)width > canvas_w) width = (size_t)(canvas_w - x);
    if(y + (int32_t)height > canvas_h) height = (size_t)(canvas_h - y);
    if(x == 0 && width >= 6) {
        if(width >= (size_t)canvas_w) {
            x = 2;
            width -= 4;
        } else if(horizontal == AlignLeft) {
            x = 2;
            width -= 2;
        }
    }
    if(horizontal == AlignRight && x + (int32_t)width >= canvas_w && width >= 4) {
        width -= 2;
    }
    if(y + (int32_t)height >= canvas_h && height > 12) {
        height -= 1;
    }
    if(!width || !height) return;

    const ElementTextStyle initial = {.font = FontSecondary};
    ElementTextStyle style = initial;
    ElementTextStyle next_style = initial;
    ElementTextBoxPage page;
    const char* next =
        elements_layout_text_box_page(canvas, &page, text, width, height, &next_style);
    if(paginate && next > text && *next) {
        size_t turn = elements_text_page_step(canvas);
        if(turn) {
            size_t pages = 1;
            while(*next) {
                const char* end =
                    elements_layout_text_box_page(canvas, &page, next, width, height, &next_style);
                if(end == next) break;
                pages++;
                next = end;
            }
            next_style = initial;
            next = text;
            for(size_t i = 0; i <= turn % pages; i++) {
                style = next_style;
                next =
                    elements_layout_text_box_page(canvas, &page, next, width, height, &next_style);
            }
        }
    }

    // Use the preferred leading where there is room for every row on this page.
    const bool preferred = page.preferred_height <= height;
    const size_t used_height = preferred ? page.preferred_height : page.min_height;
    if(vertical == AlignCenter) y += (height - used_height) / 2;
    if(vertical == AlignBottom) y += height - used_height;
    canvas_set_font(canvas, style.font);
    for(size_t i = 0; i < page.count; i++) {
        const ElementTextBoxLine* line = &page.lines[i];
        int32_t baseline = y + line->height;
        int32_t glyph_x = x;
        size_t padding = width - MIN(width, line->width);
        if(horizontal == AlignCenter) glyph_x += padding / 2;
        if(horizontal == AlignRight) glyph_x += padding;
        const char* end = line->text + line->len;
        for(const char* current = line->text; current < end;) {
            if(*current == '\e' && current + 1 < end &&
               elements_apply_text_marker(canvas, &style, current[1])) {
                current += 2;
                continue;
            }
            uint32_t codepoint = utf8_next(&current);
            size_t advance = canvas_codepoint_width(canvas, codepoint);
            if(glyph_x + (int32_t)advance > x + (int32_t)width) break;
            if(style.inverse) {
                canvas_draw_box(
                    canvas,
                    glyph_x - 1,
                    baseline - line->height - 1,
                    advance + 1,
                    line->height + line->descender + 2);
                canvas_invert_color(canvas);
            }
            canvas_draw_codepoint(canvas, glyph_x, baseline, codepoint);
            if(style.inverse) canvas_invert_color(canvas);
            glyph_x += advance;
        }
        y += preferred ? line->leading_default : line->leading_min;
    }
    canvas_set_font(canvas, FontSecondary);
}

GuiListLayout gui_list_layout(size_t height, bool header) {
    const size_t heading = header ? GUI_LIST_ROW_HEIGHT : 0;
    const size_t available = height > heading ? height - heading : 0;
    return (GuiListLayout){
        .rows = MAX(1u, available / GUI_LIST_ROW_HEIGHT),
        .top = heading + (available % GUI_LIST_ROW_HEIGHT) / 2,
    };
}

size_t gui_list_window(size_t window, size_t selection, size_t count, size_t rows) {
    if(count <= rows) return 0;
    window = MIN(window, count - rows);
    if(selection < window) return selection;
    if(selection - window >= rows) return selection - rows + 1;
    return window;
}

bool gui_list_notice_input(GuiListNotice* notice, const InputEvent* event) {
    if(!notice->page) return false;
    if(event->type == InputTypeShort || event->type == InputTypeLong) {
        if(notice->pages > 1 && event->key == InputKeyUp) {
            notice->page = MAX(1u, notice->page - 1);
        } else if(notice->pages > 1 && event->key == InputKeyDown) {
            notice->page = MIN(notice->pages, notice->page + 1);
        } else {
            notice->page = 0;
        }
    }
    return true;
}

void gui_list_draw_locked(Canvas* canvas, GuiListNotice* notice, const char* text) {
    if(!text) text = "";
    if(!notice->page) notice->page = 1;
    const int32_t margin = 4;
    const int32_t width = canvas_width(canvas) - 2 * margin;
    const int32_t height = canvas_height(canvas) - 2 * margin;
    const int32_t padding = 3;
    const Icon* icon = &I_WarningDolphin_45x42;
    const int32_t icon_width = icon_get_width(icon);
    const int32_t icon_height = icon_get_height(icon);
    const bool portrait = width < height;

    int32_t text_left = margin + padding;
    int32_t text_width = width - 2 * padding;
    int32_t text_height = height - 2 * padding;
    canvas_set_font(canvas, FontCompact);
    const int32_t line_height = canvas_current_font_height(canvas);

    const int32_t illustrated_width = text_width - (portrait ? 0 : icon_width + padding);
    const int32_t illustrated_height = text_height - (portrait ? icon_height + padding : 0);
    const bool draw_icon = illustrated_width > 0 && illustrated_height >= line_height &&
                           text_height >= icon_height &&
                           elements_wrapped_line_count(canvas, text, illustrated_width) <=
                               (size_t)(illustrated_height / line_height);
    if(draw_icon) {
        if(!portrait) text_left += icon_width + padding;
        text_width = illustrated_width;
        text_height = illustrated_height;
    }

    const size_t rows = MAX(1, text_height / line_height);
    size_t lines = elements_wrapped_line_count(canvas, text, text_width);
    if(lines > rows) {
        text_width -= 5;
        lines = elements_wrapped_line_count(canvas, text, text_width);
    }
    notice->pages = MAX(1u, (lines + rows - 1) / rows);
    notice->page = MIN(notice->page, notice->pages);
    const size_t first = (notice->page - 1) * rows;
    const int32_t visible = MIN(rows, lines - first);

    if(draw_icon && momentum_settings.popup_overlay) canvas_draw_overlay(canvas);
    canvas_set_color(canvas, ColorWhite);
    if(draw_icon) {
        canvas_draw_box(canvas, margin, margin, width, height);
    } else {
        canvas_draw_box(canvas, 0, 0, canvas_width(canvas), canvas_height(canvas));
    }
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_rframe(canvas, margin, margin, width, height, 3);
    canvas_draw_rframe(canvas, margin + 1, margin + 1, width - 2, height - 2, 2);
    if(draw_icon) {
        const int32_t icon_x = portrait ? margin + (width - icon_width) / 2 : margin + padding;
        const int32_t icon_y = portrait ? margin + height - padding - icon_height :
                                          margin + (height - icon_height) / 2;
        canvas_draw_icon(canvas, icon_x, icon_y, icon);
    }

    const int32_t baseline = margin + padding + canvas_current_font_ascent(canvas) +
                             (text_height - visible * line_height) / 2;
    elements_draw_wrapped_rows(
        canvas, text_left + text_width / 2, baseline, AlignCenter, text_width, first, rows, text);
    if(notice->pages > 1) {
        elements_scrollbar_pos(
            canvas,
            margin + width - padding - 1,
            margin + padding,
            text_height,
            notice->page - 1,
            notice->pages);
    }
}
