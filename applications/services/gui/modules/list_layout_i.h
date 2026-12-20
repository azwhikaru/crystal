#pragma once

#include <gui/canvas.h>
#include <input/input.h>

#define GUI_LIST_ROW_HEIGHT 16

typedef struct {
    uint8_t rows;
    uint8_t top;
} GuiListLayout;

/** Use the same row positions and navigation window in all languages. */
GuiListLayout gui_list_layout(size_t height, bool header);
size_t gui_list_window(size_t window, size_t selection, size_t count, size_t rows);
typedef struct {
    size_t page;
    size_t pages;
} GuiListNotice;

bool gui_list_notice_input(GuiListNotice* notice, const InputEvent* event);
void gui_list_draw_locked(Canvas* canvas, GuiListNotice* notice, const char* text);
