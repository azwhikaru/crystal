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
    int32_t x;
    int32_t y;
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

void elements_button_left(Canvas* canvas, const char* str) {
    furi_check(canvas);

    const size_t button_height = MAX(12u, canvas_current_font_height(canvas) + 1);
    const size_t vertical_offset = MAX(2u, canvas_current_font_descender(canvas));
    const size_t horizontal_offset = 3;
    const size_t string_width = canvas_string_width(canvas, str);
    const Icon* icon = &I_ButtonLeft_4x7;
    const int32_t icon_h_offset = 3;
    const int32_t icon_width_with_offset = icon->width + icon_h_offset;
    const int32_t icon_v_offset = icon->height + vertical_offset;
    const size_t button_width = string_width + horizontal_offset * 2 + icon_width_with_offset;

    const int32_t x = 0;
    const int32_t y = canvas_height(canvas);

    canvas_draw_box(canvas, x, y - button_height, button_width, button_height);
    canvas_draw_line(canvas, x + button_width + 0, y, x + button_width + 0, y - button_height + 0);
    canvas_draw_line(canvas, x + button_width + 1, y, x + button_width + 1, y - button_height + 1);
    canvas_draw_line(canvas, x + button_width + 2, y, x + button_width + 2, y - button_height + 2);

    canvas_invert_color(canvas);
    canvas_draw_icon(canvas, x + horizontal_offset, y - icon_v_offset, &I_ButtonLeft_4x7);
    canvas_draw_str(
        canvas, x + horizontal_offset + icon_width_with_offset, y - vertical_offset, str);
    canvas_invert_color(canvas);
}

void elements_button_right(Canvas* canvas, const char* str) {
    furi_check(canvas);

    const size_t button_height = MAX(12u, canvas_current_font_height(canvas) + 1);
    const size_t vertical_offset = MAX(2u, canvas_current_font_descender(canvas));
    const size_t horizontal_offset = 3;
    const size_t string_width = canvas_string_width(canvas, str);
    const Icon* icon = &I_ButtonRight_4x7;
    const int32_t icon_h_offset = 3;
    const int32_t icon_width_with_offset = icon->width + icon_h_offset;
    const int32_t icon_v_offset = icon->height + vertical_offset;
    const size_t button_width = string_width + horizontal_offset * 2 + icon_width_with_offset;

    const int32_t x = canvas_width(canvas);
    const int32_t y = canvas_height(canvas);

    canvas_draw_box(canvas, x - button_width, y - button_height, button_width, button_height);
    canvas_draw_line(canvas, x - button_width - 1, y, x - button_width - 1, y - button_height + 0);
    canvas_draw_line(canvas, x - button_width - 2, y, x - button_width - 2, y - button_height + 1);
    canvas_draw_line(canvas, x - button_width - 3, y, x - button_width - 3, y - button_height + 2);

    canvas_invert_color(canvas);
    canvas_draw_str(canvas, x - button_width + horizontal_offset, y - vertical_offset, str);
    canvas_draw_icon(
        canvas, x - horizontal_offset - icon->width, y - icon_v_offset, &I_ButtonRight_4x7);
    canvas_invert_color(canvas);
}

void elements_button_up(Canvas* canvas, const char* str) {
    furi_check(canvas);

    const Icon* icon = &I_ButtonUp_7x4;

    const size_t button_height = MAX(12u, canvas_current_font_height(canvas) + 1);
    const size_t vertical_offset = MAX(2u, canvas_current_font_descender(canvas));
    const size_t horizontal_offset = 3;
    const size_t string_width = canvas_string_width(canvas, str);
    const int32_t icon_h_offset = 3;
    const int32_t icon_width_with_offset = icon_get_width(icon) + icon_h_offset;
    const int32_t icon_v_offset = icon_get_height(icon) + (int32_t)vertical_offset;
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

    const size_t button_height = MAX(12u, canvas_current_font_height(canvas) + 1);
    const size_t vertical_offset = MAX(2u, canvas_current_font_descender(canvas));
    const size_t horizontal_offset = 3;
    const size_t string_width = canvas_string_width(canvas, str);
    const int32_t icon_h_offset = 3;
    const int32_t icon_width_with_offset = icon_get_width(icon) + icon_h_offset;
    const int32_t icon_v_offset = icon_get_height(icon) + vertical_offset + 1;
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
    furi_check(canvas);

    const size_t button_height = MAX(12u, canvas_current_font_height(canvas) + 1);
    const size_t vertical_offset = MAX(2u, canvas_current_font_descender(canvas));
    const size_t horizontal_offset = 1;
    const size_t string_width = canvas_string_width(canvas, str);
    const Icon* icon = &I_ButtonCenter_7x7;
    const int32_t icon_h_offset = 3;
    const int32_t icon_width_with_offset = icon->width + icon_h_offset;
    const int32_t icon_v_offset = icon->height + vertical_offset;
    const size_t button_width = string_width + horizontal_offset * 2 + icon_width_with_offset;

    const int32_t x = (canvas_width(canvas) - button_width) / 2;
    const int32_t y = canvas_height(canvas);

    canvas_draw_box(canvas, x, y - button_height, button_width, button_height);

    canvas_draw_line(canvas, x - 1, y, x - 1, y - button_height + 0);
    canvas_draw_line(canvas, x - 2, y, x - 2, y - button_height + 1);
    canvas_draw_line(canvas, x - 3, y, x - 3, y - button_height + 2);

    canvas_draw_line(canvas, x + button_width + 0, y, x + button_width + 0, y - button_height + 0);
    canvas_draw_line(canvas, x + button_width + 1, y, x + button_width + 1, y - button_height + 1);
    canvas_draw_line(canvas, x + button_width + 2, y, x + button_width + 2, y - button_height + 2);

    canvas_invert_color(canvas);
    canvas_draw_icon(canvas, x + horizontal_offset, y - icon_v_offset, &I_ButtonCenter_7x7);
    canvas_draw_str(
        canvas, x + horizontal_offset + icon_width_with_offset, y - vertical_offset, str);
    canvas_invert_color(canvas);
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
    if(!*text) return;

    const size_t width = elements_line_width(canvas, horizontal, x);
    if(!width) return;

    size_t lines_count = 0;
    size_t font_height = canvas_current_font_height(canvas);
    for(const char* cursor = text; *cursor;) {
        cursor += elements_get_max_bytes_to_fit(canvas, cursor, width);
        if(*cursor == '\n') cursor++;
        lines_count++;
    }
    int32_t ascent = canvas_current_font_ascent(canvas);
    int32_t descender = canvas_current_font_descender(canvas);
    int32_t baseline_adjust = vertical == AlignTop ? ascent :
                                                     (vertical == AlignCenter ? ascent / 2 : 0);
    const bool anchored_on_screen = y >= 0;
    if(vertical == AlignBottom) {
        y -= (int32_t)font_height * (int32_t)(lines_count - 1);
    } else if(vertical == AlignCenter) {
        y -= ((int32_t)font_height * (int32_t)(lines_count - 1)) / 2;
    }
    int32_t baseline = y + baseline_adjust;
    if(anchored_on_screen && baseline < ascent) baseline = ascent;

    FuriString* line = furi_string_alloc();
    for(const char* cursor = text; *cursor && baseline + descender <= bottom;) {
        size_t count = elements_get_max_bytes_to_fit(canvas, cursor, width);
        furi_string_set_strn(line, cursor, count);
        cursor += count;
        if(*cursor == '\n') cursor++;

        bool last_line = *cursor && baseline + (int32_t)font_height + descender > bottom;
        if(last_line) furi_string_cat(line, L10N(CommonEllipsis));
        elements_string_fit_width(canvas, line, width);
        canvas_draw_str_aligned(
            canvas, x, baseline, horizontal, AlignBottom, furi_string_get_cstr(line));
        if(last_line) break;
        baseline += (int32_t)font_height;
    }
    furi_string_free(line);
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
    } while(end && y < (int32_t)canvas_height(canvas));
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

static const char* elements_bubble_line(
    Canvas* canvas, FuriString* line, const char* text, size_t width, bool last) {
    size_t count = elements_get_max_bytes_to_fit(canvas, text, width);
    furi_string_set_strn(line, text, count);
    text += count;
    if(*text == '\n') text++;
    if(last && *text) furi_string_cat(line, L10N(CommonEllipsis));
    elements_string_fit_width(canvas, line, width);
    return text;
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
    size_t lines = 0;
    size_t longest = 4;
    FuriString* line = furi_string_alloc();
    for(const char* cursor = text; *cursor && lines < max_lines;) {
        cursor = elements_bubble_line(canvas, line, cursor, text_width, ++lines == max_lines);
        longest = MAX(longest, canvas_string_width(canvas, furi_string_get_cstr(line)));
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
    for(size_t i = 0; i < lines; i++) {
        text = elements_bubble_line(canvas, line, text, text_width, i + 1 == max_lines);
        canvas_draw_str(canvas, frame_x + 4, baseline, furi_string_get_cstr(line));
        baseline += font_height;
    }
    furi_string_free(line);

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

void elements_draw_fitted_text(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    Align horizontal,
    Align vertical,
    size_t width,
    const char* text) {
    if(canvas_string_width(canvas, text) <= width) {
        canvas_draw_str_aligned(canvas, x, y, horizontal, vertical, text);
    } else {
        FuriString* fitted = furi_string_alloc_set_str(text);
        elements_string_fit_width(canvas, fitted, width);
        canvas_draw_str_aligned(canvas, x, y, horizontal, vertical, furi_string_get_cstr(fitted));
        furi_string_free(fitted);
    }
}

void elements_scrollable_text_line(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    size_t width,
    FuriString* string,
    size_t scroll,
    bool ellipsis) {
    elements_scrollable_text_line_centered(canvas, x, y, width, string, scroll, ellipsis, false);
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
    furi_check(canvas);
    furi_check(string);
    FuriString* line = furi_string_alloc_set(string);
    if(canvas_string_width(canvas, furi_string_get_cstr(line)) > width) {
        bool marquee = momentum_settings.scroll_marquee;
        if(centered && !marquee) {
            centered = false;
            x -= width / 2;
        }
        size_t dots_width = canvas_string_width(canvas, L10N(CommonEllipsis));
        ellipsis = ellipsis && width >= dots_width;
        if(ellipsis) width -= dots_width;

        const char* start = furi_string_get_cstr(line);
        const char* suffix = start + furi_string_size(line);
        size_t right_width = 0;
        while(suffix > start) {
            const char* previous = utf8_previous(start, suffix);
            const char* next = previous;
            size_t glyph_width = canvas_codepoint_width(canvas, utf8_next(&next));
            if(right_width + glyph_width > width) break;
            right_width += glyph_width;
            suffix = previous;
        }
        size_t max_scroll = 0;
        for(const char* cursor = start; cursor < suffix; max_scroll++) utf8_next(&cursor);
        if(max_scroll) {
            size_t skip;
            if(marquee) {
                const size_t delay = 3;
                size_t phase = scroll % (2 * max_scroll + 2 * delay);
                if(phase < max_scroll) {
                    skip = phase;
                } else if(phase < max_scroll + delay) {
                    skip = max_scroll;
                } else if(phase < 2 * max_scroll + delay) {
                    skip = 2 * max_scroll + delay - phase;
                } else {
                    skip = 0;
                }
            } else {
                skip = MIN(scroll % (max_scroll + 3), max_scroll);
            }
            const char* cursor = start;
            while(skip--) utf8_next(&cursor);
            furi_string_right(line, cursor - start);
        }
        while(canvas_string_width(canvas, furi_string_get_cstr(line)) > width) {
            elements_trim_last_codepoint(line);
        }
        if(ellipsis) furi_string_cat(line, L10N(CommonEllipsis));
    }

    if(centered) {
        canvas_draw_str_aligned(
            canvas, x, y, AlignCenter, AlignBottom, furi_string_get_cstr(line));
    } else {
        canvas_draw_str(canvas, x, y, furi_string_get_cstr(line));
    }
    furi_string_free(line);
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

void elements_text_box(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    size_t width,
    size_t height,
    Align horizontal,
    Align vertical,
    const char* text,
    bool strip_to_dots) {
    furi_check(canvas);
    if(!text || !*text || !width || !height) return;

    ElementTextBoxLine lines[ELEMENTS_MAX_LINES_NUM] = {0};
    ElementTextStyle style = {.font = FontSecondary};
    canvas_set_font(canvas, style.font);

    size_t line_count = 0;
    size_t total_min = 0;
    size_t total_default = 0;
    const char* cursor = text;
    while(*cursor && line_count < ELEMENTS_MAX_LINES_NUM) {
        ElementTextBoxLine* line = &lines[line_count];
        line->text = cursor;
        size_t line_width = 0;
        elements_text_box_include_font(canvas, line, style.font, style.inverse);

        while(*cursor && *cursor != '\n') {
            if(*cursor == '\e' && cursor[1] &&
               elements_apply_text_marker(canvas, &style, cursor[1])) {
                cursor += 2;
                elements_text_box_include_font(canvas, line, style.font, style.inverse);
                continue;
            }

            const char* next = cursor;
            uint32_t codepoint = utf8_next(&next);
            size_t glyph_width = canvas_codepoint_width(canvas, codepoint);
            if(line_width && line_width + glyph_width > width) break;
            if(style.font == FontKeyboard && codepoint >= 0x80) {
                elements_text_box_include_font(canvas, line, FontSecondary, style.inverse);
            }
            line_width += glyph_width;
            cursor = next;
        }
        if(total_min + line->leading_min > height) {
            cursor = line->text;
            break;
        }
        line->len = cursor - line->text;
        if(*cursor == '\n') cursor++;
        size_t padding = line_width < width ? width - line_width : 0;
        if(horizontal == AlignCenter) {
            line->x = x + padding / 2;
        } else if(horizontal == AlignRight) {
            line->x = x + padding;
        } else {
            line->x = x;
        }
        total_min += line->leading_min;
        total_default += line->leading_default;
        line_count++;
    }
    bool truncated = *cursor != 0;
    if(!line_count) {
        canvas_set_font(canvas, FontSecondary);
        return;
    }

    // Lay out complete lines, using the preferred leading when it fits.
    bool default_leading = total_default <= height;
    size_t used_height = default_leading ? total_default : total_min;
    int32_t line_y = y;
    if(vertical == AlignCenter) {
        line_y += (height - used_height) / 2;
    } else if(vertical == AlignBottom) {
        line_y += height - used_height;
    }
    for(size_t i = 0; i < line_count; i++) {
        lines[i].y = line_y + lines[i].height;
        line_y += default_leading ? lines[i].leading_default : lines[i].leading_min;
    }

    style = (ElementTextStyle){.font = FontSecondary};
    canvas_set_font(canvas, style.font);
    for(size_t i = 0; i < line_count; i++) {
        ElementTextBoxLine* line = &lines[i];
        int32_t glyph_x = line->x;
        const char* end = line->text + line->len;
        bool draw_dots = truncated && strip_to_dots && i == line_count - 1;
        for(const char* current = line->text; current < end;) {
            if(*current == '\e' && current + 1 < end &&
               elements_apply_text_marker(canvas, &style, current[1])) {
                current += 2;
                continue;
            }
            uint32_t codepoint = utf8_next(&current);
            size_t glyph_width = canvas_codepoint_width(canvas, codepoint);
            size_t required =
                glyph_width + (draw_dots ? canvas_string_width(canvas, L10N(CommonEllipsis)) : 0);
            if(glyph_x + (int32_t)required > x + (int32_t)width) break;
            if(style.inverse) {
                canvas_draw_box(
                    canvas,
                    glyph_x - 1,
                    line->y - line->height - 1,
                    glyph_width + 1,
                    line->height + line->descender + 2);
                canvas_invert_color(canvas);
            }
            canvas_draw_codepoint(canvas, glyph_x, line->y, codepoint);
            if(style.inverse) canvas_invert_color(canvas);
            glyph_x += glyph_width;
        }
        if(draw_dots && glyph_x + (int32_t)canvas_string_width(canvas, L10N(CommonEllipsis)) <=
                            x + (int32_t)width) {
            canvas_draw_str(canvas, glyph_x, line->y, L10N(CommonEllipsis));
        }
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

void gui_list_draw_locked(Canvas* canvas, bool portrait, const char* text) {
    const int32_t origin = 7;
    const int32_t right = canvas_width(canvas) - origin;
    const int32_t bottom = canvas_height(canvas) - origin;
    const Icon* illustration = &I_WarningDolphin_45x42;
    const int32_t icon_width = icon_get_width(illustration);
    const int32_t icon_x = portrait ? ((int32_t)canvas_width(canvas) - icon_width) / 2 : origin + 2;
    const int32_t icon_y = bottom - 2 - icon_get_height(illustration);
    const int32_t text_x = portrait ? origin + 3 : icon_x + icon_width + 3;
    const int32_t text_y = origin + 3;
    const int32_t text_bottom = portrait ? icon_y - 1 : bottom - 3;

    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, origin + 2, origin + 2, right - origin - 4, bottom - origin - 4);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_icon(canvas, icon_x, icon_y, illustration);
    canvas_draw_rframe(canvas, origin, origin, right - origin, bottom - origin, 3);
    canvas_draw_rframe(canvas, origin + 1, origin + 1, right - origin - 2, bottom - origin - 2, 2);
    elements_text_box(
        canvas, text_x, text_y, right - text_x - 3, text_bottom - text_y,
        AlignCenter, AlignCenter, text, true);
}
