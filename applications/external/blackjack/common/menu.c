#include "menu.h"
#include <gui/elements.h>

void add_menu(Menu* menu, LocaleResource name, void (*callback)(void*)) {
    MenuItem* items = menu->items;

    menu->items = malloc(sizeof(MenuItem) * (menu->menu_count + 1));
    for(uint8_t i = 0; i < menu->menu_count; i++) {
        menu->items[i] = items[i];
    }
    free(items);

    menu->items[menu->menu_count] = (MenuItem){name, true, callback};
    menu->menu_count++;
}

void free_menu(Menu* menu) {
    free(menu->items);
    free(menu);
}

void set_menu_state(Menu* menu, uint8_t index, bool state) {
    if(menu->menu_count > index) {
        menu->items[index].enabled = state;
    }
    if(!state && menu->current_menu == index) move_menu(menu, 1);
}

void move_menu(Menu* menu, int8_t direction) {
    if(!menu->enabled) return;
    int max = menu->menu_count;
    for(int8_t i = 0; i < max; i++) {
        FURI_LOG_D(
            "MENU",
            "Iteration %i, current %i, direction %i, state %i",
            i,
            menu->current_menu,
            direction,
            menu->items[menu->current_menu].enabled ? 1 : 0);
        if(direction < 0 && menu->current_menu == 0) {
            menu->current_menu = menu->menu_count - 1;
        } else {
            menu->current_menu = (menu->current_menu + direction) % menu->menu_count;
        }
        FURI_LOG_D(
            "MENU",
            "After process current %i, direction %i, state %i",
            menu->current_menu,
            direction,
            menu->items[menu->current_menu].enabled ? 1 : 0);
        if(menu->items[menu->current_menu].enabled) {
            FURI_LOG_D("MENU", "Next menu %i", menu->current_menu);
            return;
        }
    }
    FURI_LOG_D("MENU", "Not found, setting false");
    menu->enabled = false;
}

void activate_menu(Menu* menu, void* state) {
    if(!menu->enabled) return;
    menu->items[menu->current_menu].callback(state);
}

void render_menu(Menu* menu, Canvas* canvas, uint8_t pos_x, uint8_t pos_y) {
    if(!menu->enabled) return;
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_rbox(canvas, pos_x, pos_y, menu->menu_width, 14, 2);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_rframe(canvas, pos_x, pos_y, menu->menu_width, 14, 2);
    canvas_set_font(canvas, FontSecondary);
    const int32_t center = pos_x + menu->menu_width / 2;

    FuriString* label = furi_string_alloc_set_str(locale_resource_text(menu->items[menu->current_menu].name));
    elements_scrollable_text_line_centered(
        canvas, center, pos_y + 12, menu->menu_width - 14, label, ELEMENTS_TEXT_SCROLL_AUTO, false, true);
    furi_string_free(label);
    const int left = pos_x + 5;
    const int right = pos_x + menu->menu_width - 6;
    canvas_draw_dot(canvas, left, pos_y + 5);
    canvas_draw_line(canvas, left - 1, pos_y + 6, left + 1, pos_y + 6);
    canvas_draw_dot(canvas, right, pos_y + 8);
    canvas_draw_line(canvas, right - 1, pos_y + 7, right + 1, pos_y + 7);
}
