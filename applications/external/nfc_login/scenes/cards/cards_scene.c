#include <locale/locale_strings.h>
#include "cards_scene.h"

void app_render_edit_menu(App* app) {
    widget_reset(app->widget);
    widget_add_string_element_ref(app->widget, 0, 0, AlignLeft, AlignTop, FontPrimary, L10N_REF(UiEditCard));
    const LocaleResource items[] = {L10N_REF(UiName), L10N_REF(UiPassword), L10N_REF(UiUID), L10N_REF(UiDelete)};
    for(size_t i = 0; i < 4; i++) {
        char line[32];
        snprintf(line, sizeof(line), "%s %s", (i == app->edit_menu_index) ? ">" : " ", locale_resource_text(items[i]));
        widget_add_string_element(app->widget, 0, 12 + i * 12, AlignLeft, AlignTop, FontSecondary, line);
    }
}

void app_render_card_list(App* app) {
    widget_reset(app->widget);
    widget_add_string_element_ref(app->widget, 0, 0, AlignLeft, AlignTop, FontPrimary, L10N_REF(UiCards));
    if(app->card_count == 0) {
        widget_add_string_element_ref(app->widget, 0, 20, AlignLeft, AlignTop, FontSecondary, L10N_REF(UiNoCardsStored));
    } else {
        for(uint8_t i = 0; i < CARD_LIST_VISIBLE_ITEMS; i++) {
            size_t card_index = app->card_list_scroll_offset + i;
            if(card_index < app->card_count) {
                char line[64];
                const char* nav_marker = (card_index == app->selected_card) ? ">" : " ";
                const char* active_marker = (app->has_active_selection && card_index == app->active_card_index) ? "*" : " ";
                snprintf(line, sizeof(line), "%s%s %zu. %s",
                         nav_marker, active_marker, card_index + 1, app->cards[card_index].name);
                widget_add_string_element(app->widget, 0, 12 + i * 10, AlignLeft, AlignTop, FontSecondary, line);
            }
        }
    }
    widget_add_string_element_ref(app->widget, 0, 52, AlignLeft, AlignTop, FontSecondary, L10N_REF(UiOKSelHoldOKEditImport));
}