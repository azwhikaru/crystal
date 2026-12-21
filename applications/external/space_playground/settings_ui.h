#ifndef SETTINGS_UI_H
#define SETTINGS_UI_H

#include "gui/view.h"
#include <gui/gui.h>
#include <gui/view_dispatcher.h>
#include <gui/modules/variable_item_list.h>
#include <locale/locale_strings.h>

#include "settings.h"
#include "common.h"

VariableItemList* settings_list;

void settings_ui_clear() {
    if(settings_list) {
        variable_item_list_reset(settings_list);
        variable_item_list_free(settings_list);
        settings_list = NULL;
    }
}

#define LAUNCH_STEPS 40

static void setting_display(VariableItem* item, double value, int decimals) {
    char text[16];
    snprintf(text, sizeof(text), "%.*f", decimals, value);
    variable_item_set_current_value_text(item, text);
}

static void setting_add(
    LocaleResource label,
    uint8_t count,
    double min,
    double max,
    double current,
    int decimals,
    VariableItemChangeCallback callback) {
    VariableItem* item = variable_item_list_add_ref(settings_list, label, count, callback, NULL);
    const double value = CLAMP(current, max, min);
    const double position = (value - min) * (count - 1) / (max - min);
    variable_item_set_current_value_index(item, (uint8_t)(position + (double)0.5));
    setting_display(item, value, decimals);
}

#define SETTING_STEPS(min, max) ((max) - (min) + 1)

#define SETTING_INT_CALLBACK(name, field, min, max)                       \
    static void name(VariableItem* item) {                               \
        const int index = variable_item_get_current_value_index(item);  \
        settings.field = CLAMP((min) + index, (max), (min));            \
        setting_display(item, settings.field, 0);                       \
        settings_save();                                                \
    }

SETTING_INT_CALLBACK(gravity_cb, gravity_force, GRAVITY_MIN, GRAVITY_MAX)
SETTING_INT_CALLBACK(planets_cb, num_planets, PLANETS_MIN, PLANETS_MAX)
SETTING_INT_CALLBACK(grid_speed_cb, grid_speed, GRID_SPEED_MIN, GRID_SPEED_MAX)
SETTING_INT_CALLBACK(grid_space_cb, grid_spacing, GRID_SPACING_MIN, GRID_SPACING_MAX)
SETTING_INT_CALLBACK(trail_cb, trail_duration, TRAIL_MIN, TRAIL_MAX)
SETTING_INT_CALLBACK(asteroid_cb, asteroid_speed, ASTEROID_SPEED_MIN, ASTEROID_SPEED_MAX)
SETTING_INT_CALLBACK(debris_cb, debri_count, DEBRIS_MIN, DEBRIS_MAX)

static void launch_cb(VariableItem* item) {
    const uint8_t index = variable_item_get_current_value_index(item);
    settings.launch_interval = LAUNCH_MIN + index * (LAUNCH_MAX - LAUNCH_MIN) / (LAUNCH_STEPS - 1);
    setting_display(item, settings.launch_interval, 2);
    settings_save();
}

static void create_items(void) {
    variable_item_list_reset(settings_list);
    setting_add(
        L10N_REF(Gravity),
        SETTING_STEPS(GRAVITY_MIN, GRAVITY_MAX),
        GRAVITY_MIN,
        GRAVITY_MAX,
        settings.gravity_force,
        0,
        gravity_cb);
    setting_add(
        L10N_REF(Planets), SETTING_STEPS(PLANETS_MIN, PLANETS_MAX),
        PLANETS_MIN, PLANETS_MAX, settings.num_planets, 0, planets_cb);
    setting_add(
        L10N_REF(AsteroidInterval), LAUNCH_STEPS,
        LAUNCH_MIN, LAUNCH_MAX, settings.launch_interval, 2, launch_cb);
    setting_add(
        L10N_REF(GridSpeed), SETTING_STEPS(GRID_SPEED_MIN, GRID_SPEED_MAX),
        GRID_SPEED_MIN, GRID_SPEED_MAX, settings.grid_speed, 0, grid_speed_cb);
    setting_add(
        L10N_REF(GridSpacing), SETTING_STEPS(GRID_SPACING_MIN, GRID_SPACING_MAX),
        GRID_SPACING_MIN, GRID_SPACING_MAX, settings.grid_spacing, 0, grid_space_cb);
    setting_add(
        L10N_REF(TrailDuration), SETTING_STEPS(TRAIL_MIN, TRAIL_MAX),
        TRAIL_MIN, TRAIL_MAX, settings.trail_duration, 0, trail_cb);
    setting_add(
        L10N_REF(AsteroidSpeed), SETTING_STEPS(ASTEROID_SPEED_MIN, ASTEROID_SPEED_MAX),
        ASTEROID_SPEED_MIN, ASTEROID_SPEED_MAX, settings.asteroid_speed, 0, asteroid_cb);
    setting_add(
        L10N_REF(DebrisCount), SETTING_STEPS(DEBRIS_MIN, DEBRIS_MAX),
        DEBRIS_MIN, DEBRIS_MAX, settings.debri_count, 0, debris_cb);
}

void settings_ui_init(void) {
    settings_ui_clear();
    settings_list = variable_item_list_alloc();

    create_items();
}

void settings_ui_open(ViewDispatcher* view_dispatcher) {
    view_dispatcher_switch_to_view(view_dispatcher, SETTINGS_VIEW_ID);
}

uint32_t settings_ui_previous_callback(void* ctx) {
    UNUSED(ctx);
    view_dispatcher_switch_to_view(view_dispatcher, MAIN_VIEW_ID);

    return 0;
}

#endif
