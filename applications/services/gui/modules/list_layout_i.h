#pragma once

#include <gui/canvas.h>

typedef struct {
    uint8_t row_height;
    uint8_t rows;
    uint8_t top;
} GuiListLayout;

/** Default text has a full-height row for CJK glyphs and space between items. */
bool gui_list_uses_cjk_spacing(void);
GuiListLayout gui_list_layout(size_t height, bool header);
size_t gui_list_window(size_t window, size_t selection, size_t count, size_t rows);
void gui_list_draw_locked(Canvas* canvas, bool portrait, const char* text);
