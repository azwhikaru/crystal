#pragma once

#include <gui/canvas.h>

#define GUI_LIST_ROW_HEIGHT 16

typedef struct {
    uint8_t rows;
    uint8_t top;
} GuiListLayout;

/** Use the same row positions and navigation window in all languages. */
GuiListLayout gui_list_layout(size_t height, bool header);
size_t gui_list_window(size_t window, size_t selection, size_t count, size_t rows);
void gui_list_draw_locked(Canvas* canvas, bool portrait, const char* text);
